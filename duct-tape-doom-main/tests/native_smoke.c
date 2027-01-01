#include "p_deathpack.h"
#include "p_arena.h"
static void (*arena_original_sound)(int);
static int arena_unsafe_calls,arena_safe_calls;
static void arena_test_sound(int safe){if(safe)arena_safe_calls++;else arena_unsafe_calls++;if(arena_original_sound)arena_original_sound(safe);}
#include "../platform/toasty_chance.h"
/* Exercise an actual level and complete native save/load without desktop input. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "doomdef.h"
#include "doomstat.h"
#include "run_highlights.h"
#include "d_main.h"
#include "g_game.h"
#include "i_system.h"
#include "i_sound.h"
#include "m_argv.h"
#include "r_state.h"
#include "r_main.h"
#include "g_mapinfo.h"
#include "s_sound.h"
#include "sounds.h"
#include "p_local.h"
#include "p_tick.h"
#include "p_side_doors.h"
#include "p_bosshealth.h"
#include "w_wad.h"
#include "m_swap.h"
#include "doomdata.h"
#include "p_rewind.h"
#include "p_run_replay.h"
#include "p_berserk.h"
#include "p_corpse_gibs.h"
#include "z_zone.h"
#include "p_digwall.h"
#include "p_solid.h"
#include "p_fluid.h"
#include "p_notices.h"
#include "m_bbox.h"
#include "d_items.h"
#include "st_stuff.h"
#ifdef DOOM_RENDER3D
#include "../platform/i_render3d.h"
#include "../platform/mod_soundbank.h"
#endif
extern void A_PosAttack(mobj_t *actor);
extern void P_XYMovement(mobj_t *actor);
extern unsigned I_NamedSoundStarts(void);
#include <SDL3/SDL.h>
#ifndef DOOM_TEST_REAL_STARTUP
#include <SDL3/SDL_main.h>
#endif

static int notice_count(int kind){noticeevent_t e;int n=0;while(P_PopNotice(0,&e))if(e.kind==kind)++n;return n;}
static void test_notices(void){
    player_t* p=&players[0];int oldtime=leveltime,oldkills=p->killcount,oldhealth=p->health;
    int oldweapon=p->readyweapon;unsigned char saved[NOTICE_SAVE_BYTES];
    P_NoticeNewGame();P_NoticeLevel();
    P_NoticeWeapon(p,wp_bfg);P_NoticeWeapon(p,wp_bfg);
    if(notice_count(N_WEAPON)!=1)I_Error("Weapon discovery did not deduplicate");
    if(P_SaveNotices(saved)!=NOTICE_SAVE_BYTES)I_Error("Notice save size");
    P_NoticeNewGame();P_LoadNotices(saved,sizeof(saved));P_NoticeWeapon(p,wp_bfg);
    if(notice_count(N_WEAPON))I_Error("Saved weapon discovery replayed");
    for(int k=0;k<N_COUNT;++k){int mask=0;noticeevent_t e;
        for(int v=0;v<3;++v)P_Notice(0,k,0);
        while(P_PopNotice(0,&e))mask|=1<<e.variant;
        if(mask!=7)I_Error("Missing notice variant %d",k);
    }
    mobj_t* boss=P_SpawnMobj(p->mo->x+256*FRACUNIT,p->mo->y,ONFLOORZ,MT_CYBORG);
    P_DamageMobj(boss,p->mo,p->mo,100000);P_RemoveMobj(boss);
    if(notice_count(N_CYBER)!=1)I_Error("Cyberdemon kill notice hook");
    boss=P_SpawnMobj(p->mo->x+256*FRACUNIT,p->mo->y,ONFLOORZ,MT_SPIDER);
    P_DamageMobj(boss,p->mo,p->mo,100000);P_RemoveMobj(boss);
    if(notice_count(N_SPIDER)!=1)I_Error("Mastermind kill notice hook");
    P_NoticeLevel();mobj_t target={0},barrel={0};target.info=&mobjinfo[MT_BRUISER];target.type=MT_BRUISER;barrel.type=MT_BARREL;
    for(int n=0;n<3;++n)P_NoticeKill(p->mo,&target,&barrel);
    noticeevent_t e;int chain=0,multi=0;while(P_PopNotice(0,&e)){chain+=e.kind==N_CHAIN;multi+=e.kind==N_MULTI;}
    if(chain!=1||multi!=1)I_Error("Barrel and multi-kill grouping");
    leveltime++;for(int n=0;n<3;++n)P_NoticeKill(p->mo,&target,&barrel);
    if(P_PopNotice(0,&e))I_Error("Combat notice cooldown");
    p->readyweapon=wp_fist;P_NoticeKill(p->mo,&target,p->mo);
    if(notice_count(N_FISTS)!=1)I_Error("Tough fist kill notice");
    P_NoticeLevel();p->health=5;P_NoticeDamage(p,1,&target);leveltime=((leveltime/35)+6)*35;
    P_NoticeTick(p);if(notice_count(N_CLOSE)!=1)I_Error("Close call after combat");
    // All four awards remain spent after the old cooldown and across save/load.
    p->readyweapon=wp_fist;
    for(int n=0;n<3;++n)P_NoticeKill(p->mo,&target,&barrel);
    P_NoticeKill(p->mo,&target,p->mo);while(P_PopNotice(0,&e)){}
    P_SaveNotices(saved);P_NoticeNewGame();P_LoadNotices(saved,sizeof(saved));
    leveltime+=35*30;
    for(int n=0;n<3;++n)P_NoticeKill(p->mo,&target,&barrel);
    P_NoticeKill(p->mo,&target,p->mo);
    P_NoticeDamage(p,1,&target);leveltime=((leveltime/35)+6)*35;P_NoticeTick(p);
    if(P_PopNotice(0,&e))I_Error("Once-per-map award replayed after save/load");
    P_NoticeLevel();
    for(int n=0;n<3;++n)P_NoticeKill(p->mo,&target,&barrel);
    P_NoticeKill(p->mo,&target,p->mo);
    P_NoticeDamage(p,1,&target);leveltime=((leveltime/35)+6)*35;P_NoticeTick(p);
    int awards=0;while(P_PopNotice(0,&e))if(e.kind>=N_CLOSE&&e.kind<=N_FISTS)awards|=1<<(e.kind-N_CLOSE);
    if(awards!=15)I_Error("New map did not reset combat awards");
    P_NoticeLevel();p_noticecombat=0;P_NoticeKill(p->mo,&target,p->mo);
    p_noticecombat=1;P_NoticeKill(p->mo,&target,p->mo);
    if(notice_count(N_FISTS)!=1)I_Error("Disabled notices consumed award");
    P_NoticeLevel();P_NoticeDamage(p,1,p->mo);leveltime=((leveltime/35)+6)*35;
    P_NoticeTick(p);if(notice_count(N_CLOSE))I_Error("Self damage triggered close call");
    P_NoticeLevel();P_NoticeDamage(p,1,NULL);leveltime=((leveltime/35)+6)*35;
    P_NoticeTick(p);if(notice_count(N_CLOSE))I_Error("Environmental damage triggered close call");
    P_NoticeLevel();P_NoticeDamage(p,1,&target);leveltime=((leveltime/35)+22)*35;
    P_NoticeTick(p);if(notice_count(N_CLOSE))I_Error("Stale enemy damage triggered close call");
    P_NoticeLevel();P_NoticeDamage(p,1,&target);P_SaveNotices(saved);
    saved[16]=1; // Old unattributed low-health flag in the first player's record.
    P_LoadNotices(saved,sizeof(saved));leveltime=((leveltime/35)+6)*35;
    P_NoticeTick(p);if(notice_count(N_CLOSE))I_Error("Legacy pending close call replayed");
    p->health=oldhealth;p->killcount=oldkills;p->readyweapon=oldweapon;leveltime=oldtime;
    P_NoticeNewGame();P_NoticeLevel();
    puts("Special notices: variants, save persistence, boss hooks, combat grouping and once-per-map awards passed.");
}

static int stage, saved_ammo, saved_health, player_flashes, enemy_flashes;
static int test_weapon=wp_pistol,test_ammo=am_clip;
static int test_episode=1,test_start;
static int routed_sounds;
static fixed_t aim_velocity[3];static int aim_exploded;
static void capture_aim_impact(mobj_t *m){aim_velocity[0]=m->momx;aim_velocity[1]=m->momy;aim_velocity[2]=m->momz;aim_exploded=1;}
static void test_projectile_pitch(void){
    boolean oldfree=freeaim;float oldpitch=tourpitch;void (*oldhook)(mobj_t*)=R_RocketImpact;
    R_RocketImpact=capture_aim_impact;freeaim=true;
    for(int kind=0;kind<3;++kind)for(int dir=-1;dir<=1;++dir){
        mobjtype_t type=kind==0?MT_ROCKET:kind==1?MT_PLASMA:MT_BFG;
        tourpitch=dir*.65f;aim_exploded=0;P_SpawnPlayerMissile(players[0].mo,type);
        mobj_t *m=(mobj_t*)thinkercap.prev;
        if(m->type!=type||m->target!=players[0].mo)I_Error("Missing aimed projectile");
        if(!aim_exploded){aim_velocity[0]=m->momx;aim_velocity[1]=m->momy;aim_velocity[2]=m->momz;}
        if((dir>0&&aim_velocity[2]<=0)||(dir<0&&aim_velocity[2]>=0)||(dir==0&&aim_velocity[2]!=0))I_Error("Projectile did not follow vertical aim");
        double speed=sqrt((double)aim_velocity[0]*aim_velocity[0]+(double)aim_velocity[1]*aim_velocity[1]+(double)aim_velocity[2]*aim_velocity[2]);
        if(fabs(speed-m->info->speed)>FRACUNIT*.02)I_Error("Aimed projectile changed total speed");
        P_RemoveMobj(m);
    }
    R_RocketImpact=oldhook;freeaim=oldfree;tourpitch=oldpitch;
    puts("Rocket/plasma/BFG upward, downward and level aim preserves projectile speed.");
}
static void test_fast_pistol(void){
    if(!M_CheckParm("-fluidweapons"))return;
    extern int p_fluidfastpistol;
    int setting=p_fluidfastpistol;
    player_t *p=&players[0];
    for(int fast=0;fast<=1;++fast){
        p_fluidfastpistol=fast;p->readyweapon=wp_pistol;p->pendingweapon=wp_nochange;
        p->weaponowned[wp_pistol]=true;p->ammo[am_clip]=50;p->cmd.buttons=BT_ATTACK;
        P_SetupPsprites(p);P_FireWeapon(p);
        for(int tic=0;tic<30;++tic)P_MovePsprites(p);
        if(p->ammo[am_clip]!=(fast?46:47))I_Error("Pistol cadence mismatch fast=%d ammo=%d",fast,p->ammo[am_clip]);
    }
    p->cmd.buttons=0;p_fluidfastpistol=setting;P_SetupPsprites(p);
    p->readyweapon=wp_missile;p->weaponowned[wp_missile]=true;p->ammo[am_misl]=10;P_SetupPsprites(p);P_FireWeapon(p);
    if(p->psprites[ps_weapon].tics!=2||p->ammo[am_misl]!=10)I_Error("Fluid rocket windup mismatch");
    P_MovePsprites(p);if(p->ammo[am_misl]!=10)I_Error("Rocket fired before its source tick");
    P_MovePsprites(p);if(p->ammo[am_misl]!=9||p->psprites[ps_weapon].tics!=12)I_Error("Rocket launch or recovery timing mismatch");
    p->readyweapon=wp_pistol;P_SetupPsprites(p);
    puts("Pistol: optional 10-tic fast and 14-tic normal firing cadence passed.");
}
static int aggressiveShotsCount,aggressiveShotTimes[16],aggressiveShotHits[16];
static mobj_t *aggressiveTestActor;
static void aggressive_flash(mobj_t *actor,int weapon,int projectile){
    if(actor==aggressiveTestActor&&aggressiveShotsCount<16)aggressiveShotTimes[aggressiveShotsCount++]=leveltime;
}
static void aggressive_contact(mobj_t *target,mobj_t *inflictor,mobj_t *source,int damage){
    if(source==aggressiveTestActor&&target==players[0].mo&&aggressiveShotsCount>0)aggressiveShotHits[aggressiveShotsCount-1]=1;
}
static int adaptiveHits;
static void adaptiveContact(mobj_t *target,mobj_t *inflictor,mobj_t *source,int damage){
    if(source==aggressiveTestActor && target==players[0].mo) ++adaptiveHits;
}

static mobj_t *adaptiveMonster(mobjtype_t type,int distance){
    mobj_t *p=players[0].mo;
    for(int i=0;i<8;i++){
        int dx[]={1,-1,0,0,1,-1,1,-1},dy[]={0,0,1,-1,1,1,-1,-1};
        int d=(i<4?distance:distance*2/3)*FRACUNIT;
        mobj_t *m=P_SpawnMobj(p->x+dx[i]*d,p->y+dy[i]*d,ONFLOORZ,type);
        m->target=p;m->reactiontime=0;
        if(P_CheckPosition(m,m->x,m->y) && P_CheckSight(m,p) && m->z==p->floorz){
            aggressiveTestActor=m;
            return m;
        }
        P_RemoveMobj(m);
    }
    I_Error("No adaptive test lane for %d at %d",type,distance);
    return NULL;
}

// Optional telemetry for the attack visualizer. Run after the assertions so
// advancing the projectiles cannot affect the accuracy or frequency samples.
static void traceAdaptiveAttacks(void){
    extern void A_Chase(mobj_t*);
    FILE *log=fopen("attacks.csv","w");
    if(!log) I_Error("Cannot write attack trace");
    mobjtype_t types[]={MT_POSSESSED,MT_TROOP,MT_TROOP,MT_SERGEANT,MT_HEAD};
    for(int k=0;k<5;k++){
        int ok=0;
        for(int attempt=0;attempt<128 && !ok;attempt++){
            int melee=k==2||k==3;
            mobj_t *m=adaptiveMonster(types[k],melee?96:160),*p=players[0].mo;
            thinker_t *last=thinkercap.prev;
            aggressiveShotsCount=adaptiveHits=0;
            p->momx=p->momy=0;
            if(k==3) A_Chase(m);else P_SetMobjState(m,m->info->missilestate);
            if(k==3 && m->state!=&states[S_SARG_ATK1]){P_RemoveMobj(m);continue;}
            for(int t=0;t<=32;t++){
                fprintf(log,"%d,%d,%d,0,%f,%f,%f,%d,%d\n",k,attempt,t,(m->x-p->x)/65536.,(m->y-p->y)/65536.,(m->z-p->z)/65536.,aggressiveShotsCount,adaptiveHits);
                int n=0;
                for(thinker_t *th=last->next;th!=&thinkercap;th=th->next){
                    if(th->function.acp1!=(actionf_p1)P_MobjThinker) continue;
                    mobj_t *s=(mobj_t*)th;
                    if(s->type!=MT_HEADSHOT && s->type!=MT_TROOPSHOT) continue;
                    fprintf(log,"%d,%d,%d,%d,%f,%f,%f,%d,0\n",k,attempt,t,++n,(s->x-p->x)/65536.,(s->y-p->y)/65536.,(s->z-p->z)/65536.,!!(s->flags&MF_MISSILE));
                    if(t==32) P_RemoveMobj(s);
                    else if(s->flags&MF_MISSILE) P_MobjThinker(s);
                }
                if(t==18 && k==0) ok=aggressiveShotsCount==2 && adaptiveHits>=4;
                if(t==16 && k==1) ok=n==3;
                if(t==10 && k==4) ok=n==2 && (m->momx||m->momy);
                if(t==16 && melee) ok=adaptiveHits>0;
                if(t<32){leveltime++;P_MobjThinker(m);}
            }
            P_RemoveMobj(m);
        }
        if(!ok) I_Error("Missing adaptive trace %d",k);
    }
    fclose(log);
}

static void testAdaptiveAI(void){
    extern int prndindex;
    extern void A_Chase(mobj_t*);
    player_t *p=&players[0];
    p->cheats|=CF_GODMODE;
    R_MuzzleFlash=aggressive_flash;R_DamageHit=adaptiveContact;
    if(p_adaptiveai) I_Error("Adaptive AI default must be off");
    P_SetAdaptiveAI(1);
    for(int window=1;window<=2;window++){
        P_AdaptiveTick();
        p->killcount+=2;
        for(int i=1;i<8*TICRATE-1;i++) P_AdaptiveTick();
        if(P_AdaptiveLevel()!=window-1) I_Error("Adaptive ramp early");
        P_AdaptiveTick();
        if(P_AdaptiveLevel()!=window) I_Error("Adaptive ramp failed at %d",window);
    }
    unsigned char data[64];
    if(P_AdaptiveSave(NULL)>sizeof(data)) I_Error("Adaptive test buffer too small");
    int size=P_AdaptiveSave(data);
    p->health-=30;P_AdaptiveTick();
    if(P_AdaptiveLevel()) I_Error("Adaptive pressure remained after damage");
    p->health+=30;
    if(!size || P_AdaptiveLoad(data,size)!=size || P_AdaptiveLevel()!=2) I_Error("Adaptive restore failed");
    demoplayback=true;if(P_AdaptiveLevel()) I_Error("Adaptive demo guard");demoplayback=false;
    netgame=true;if(P_AdaptiveLevel()) I_Error("Adaptive net guard");netgame=false;

    G_SaveGame(4,"Adaptive test");
    {extern void G_DoSaveGame(void);extern boolean sendsave;sendsave=false;G_DoSaveGame();}
    P_AdaptiveLoad(NULL,0);
    G_LoadGame("doomsav4.dsg");G_DoLoadGame();
    if(P_AdaptiveLevel()!=2) I_Error("Save game lost adaptive pressure");
    remove("doomsav4.dsg");
    mobj_t *z=adaptiveMonster(MT_POSSESSED,160);
    int hits[2]={0};
    for(int on=0;on<=1;on++){
        P_SetAdaptiveAI(on);P_AdaptiveLoad(data,size);
        for(int i=0;i<256;i++){
            prndindex=i;adaptiveHits=0;
            P_SetMobjState(z,S_POSS_ATK2);
            hits[on]+=adaptiveHits!=0;
        }
    }
    if(hits[1]<=hits[0]) I_Error("Accuracy did not improve %d %d",hits[0],hits[1]);
    int bursts=0;
    for(int i=0;i<32;i++){
        aggressiveShotsCount=0;P_SetMobjState(z,S_POSS_ATK1);
        for(int j=0;j<18;j++){leveltime++;P_MobjThinker(z);}
        if(aggressiveShotsCount==2) ++bursts;
        else if(aggressiveShotsCount!=1) I_Error("Unexpected zombie burst");
    }
    if(!bursts || bursts==32) I_Error("Zombie burst frequency");
    P_RemoveMobj(z);
    for(int imp=0;imp<=1;imp++){
        mobj_t *m=adaptiveMonster(imp?MT_TROOP:MT_HEAD,160);
        P_SetAdaptiveAI(0);
        P_SetAdaptiveAI(1);
        for(int stage=0;stage<4;stage++){
            if(!stage) P_AdaptiveTick();
            else if(stage<3){
                p->killcount+=2;
                for(int tick=stage==1;tick<8*TICRATE;tick++) P_AdaptiveTick();
            } else {
                p->health-=25;
                P_AdaptiveTick();
            }
            int multi=0,dodge=0;
            for(int i=0;i<256;i++){
                prndindex=i;
                m->momx=m->momy=0;
                thinker_t *last=thinkercap.prev;
                P_SetMobjState(m,imp?S_TROO_ATK3:S_HEAD_ATK3);
                int n=0;angle_t previous=0;
                for(thinker_t *t=last->next;t!=&thinkercap;t=t->next){
                    if(t->function.acp1!=(actionf_p1)P_MobjThinker) continue;
                    mobj_t *shot=(mobj_t*)t;
                    if(shot->type!=(imp?MT_TROOPSHOT:MT_HEADSHOT)) continue;
                    if(n && shot->angle==previous) I_Error("Stacked volley");
                    previous=shot->angle;++n;P_RemoveMobj(shot);
                }
                if(n==(imp?3:2)) ++multi;
                else if(n!=1) I_Error("Bad adaptive projectile count %d",n);
                if(m->momx||m->momy) ++dodge;
            }
            printf("Adaptive %s stage %d: %d volleys in 256 attacks\n",imp?"Imp":"Caco",stage,multi);
            if(stage==0 && (multi<10 || multi>50)) I_Error("Baseline volley rate");
            if(stage==1 && (multi<50 || multi>80)) I_Error("Medium volley rate");
            if(stage==2 && (multi<(imp?110:70) || multi>(imp?145:105) || (!imp && !dodge))) I_Error("Maximum volley rate");
            if(stage==3 && multi) I_Error("Volley during recovery");
        }
        p->health+=25;
        P_AdaptiveLoad(data,size);
        P_RemoveMobj(m);
        int struck=0;
        for(int i=0;i<64 && !struck;i++){
            m=adaptiveMonster(imp?MT_TROOP:MT_SERGEANT,96);
            adaptiveHits=0;
            if(imp) P_SetMobjState(m,S_TROO_ATK1);else A_Chase(m);
            if(m->state==&states[imp?S_TROO_ATK1:S_SARG_ATK1]){
                for(int j=0;j<8;j++) P_MobjThinker(m);
                if((m->momx||m->momy) && (!imp||m->momz>0)){
                    for(int j=0;j<8;j++) P_MobjThinker(m);
                    struck=adaptiveHits;
                }
            }
            P_RemoveMobj(m);
        }
        if(!struck) I_Error("Adaptive melee failed imp=%d",imp);
    }
    printf("Adaptive AI passed: %d vs %d zombie hits, %d bursts, Imp leap and Pinky charge landed.\n",hits[1],hits[0],bursts);
    if(getenv("DOOM_TRACE_ADAPTIVE")) traceAdaptiveAttacks();
    I_Quit();
}

static void test_aggressive_ai(void){
    extern int p_fluidfastpistol;
    extern boolean P_CheckMissileRange(mobj_t *actor);
    int enabled=p_aggressiveai,oldtime=leveltime,fast=p_fluidfastpistol;
    fixed_t laneX=0,laneY=0;
    player_t *player=&players[0];mobj_t *target=player->mo;
    int cheats=player->cheats;fixed_t mx=target->momx,my=target->momy;
    void (*flash)(mobj_t*,int,int)=R_MuzzleFlash;
    void (*damageHook)(mobj_t*,mobj_t*,mobj_t*,int)=R_DamageHit;R_DamageHit=aggressive_contact;
    P_SetAggressiveAI(1);player->cheats|=CF_GODMODE;R_MuzzleFlash=aggressive_flash;
    for(int mode=0;mode<3;++mode){
        mobj_t *actor=NULL;p_fluidfastpistol=mode==1;
        for(int direction=0;direction<4;++direction){
            fixed_t x=target->x+(direction==0?64:direction==1?-64:0)*FRACUNIT;
            fixed_t y=target->y+(direction==2?64:direction==3?-64:0)*FRACUNIT;
            actor=P_SpawnMobj(x,y,ONFLOORZ,mode==2?MT_SHOTGUY:MT_POSSESSED);actor->target=target;actor->reactiontime=0;
            if(P_CheckPosition(actor,x,y)&&P_CheckMissileRange(actor))break;
            P_RemoveMobj(actor);actor=NULL;
        }
        if(!actor)I_Error("No clear firing lane for aggressive AI test");
        laneX=actor->x;laneY=actor->y;
        aggressiveTestActor=actor;aggressiveShotsCount=0;memset(aggressiveShotHits,0,sizeof(aggressiveShotHits));
        P_SetMobjState(actor,actor->info->missilestate);
        for(int tic=0;tic<700&&aggressiveShotsCount<12;++tic){++leveltime;P_MobjThinker(actor);}
        int expected=mode==2?37:(mode==1&&P_FluidWeaponsEnabled()?10:14);
        if(aggressiveShotsCount<12)I_Error("Aggressive shooter stopped firing mode %d",mode);
        int hitIntervals=0;
        for(int n=1;n<aggressiveShotsCount;++n){
            int interval=aggressiveShotTimes[n]-aggressiveShotTimes[n-1];
            if(aggressiveShotHits[n-1]){++hitIntervals;if(interval!=expected)I_Error("Aggressive cadence after hit mode %d: %d vs %d",mode,interval,expected);}
            else if(interval<expected)I_Error("Miss unexpectedly accelerated firing");
        }
        if(hitIntervals<5)I_Error("Not enough successful hits to test sustained firing");
        // Real projectile feedback: a miss requests a movement burst; a hit does not.
        P_AggressiveRemove(actor);mobj_t missile={0};P_AggressiveMissile(&missile,actor);P_AggressiveImpact(&missile);
        if(P_CheckMissileRange(actor))I_Error("Missed projectile did not request repositioning");
        P_AggressiveRemove(actor);P_AggressiveMissile(&missile,actor);P_AggressiveContact(target,&missile,actor);P_AggressiveImpact(&missile);
        if(!P_CheckMissileRange(actor))I_Error("Successful projectile incorrectly requested repositioning");
        actor->health=100;P_AggressiveDamage(actor,target,target,40);
        if(P_CheckMissileRange(actor))I_Error("Heavy damage did not stagger shooter");
        P_RemoveMobj(actor);
    }
    {
        extern void A_Chase(mobj_t*);
        mobj_t *fat=P_SpawnMobj(laneX,laneY,ONFLOORZ,MT_FATSO),aim;
        fat->target=target;fat->reactiontime=0;fat->threshold=100;
        for(int volley=0;volley<3;++volley)A_Chase(fat);
        if(!P_AggressiveBarrageAim(fat,&aim))I_Error("Mancubus did not start occasional barrage");
        fixed_t originalX=target->x;target->x+=128*FRACUNIT;
        if(!P_AggressiveBarrageAim(fat,&aim)||aim.x!=originalX)I_Error("Barrage incorrectly tracks moving target");
        target->x=originalX;leveltime+=161;
        if(P_AggressiveBarrageAim(fat,&aim))I_Error("Mancubus barrage did not expire");
        P_RemoveMobj(fat);
    }
    demoplayback=true;if(P_AggressiveEnabled())I_Error("Aggressive AI changed demos");demoplayback=false;
    P_SetAggressiveAI(0);if(P_AggressiveStateTics(target,S_POSS_ATK1,10)!=10)I_Error("Disabled AI changed animation timings");
    P_SetAggressiveAI(enabled);leveltime=oldtime;p_fluidfastpistol=fast;player->cheats=cheats;target->momx=mx;target->momy=my;R_MuzzleFlash=flash;R_DamageHit=damageHook;aggressiveTestActor=NULL;
    puts("Aggressive AI: live pistol/shotgun cadence, projectile hits/misses, heavy-hit stagger, fixed-position barrages and demo guards passed.");
}
static void test_advanced_tactics(void){
    int setting=p_advancedtactics,oldtime=leveltime;P_SetAdvancedTactics(1);
    mobj_t target={0},actor={0},aim;target.health=100;target.flags=MF_SHOOTABLE;
    target.x=512*FRACUNIT;target.momx=12*FRACUNIT;
    actor.health=100;actor.flags=MF_COUNTKILL;actor.target=&target;actor.type=MT_CYBORG;
    P_TacticsFired(&actor);
    if(!P_TacticsAim(&actor,&aim)||aim.x<=target.x||aim.x>target.x+96*FRACUNIT)I_Error("Predictive rocket aim not bounded");
    P_TacticsRemove(&actor);actor.type=MT_FATSO;
    if(!P_TacticsAim(&actor,&aim))I_Error("Focused mancubus volley missing");
    fixed_t locked=aim.x;target.x+=128*FRACUNIT;P_TacticsFired(&actor);
    if(!P_TacticsAim(&actor,&aim)||aim.x!=locked)I_Error("Focused volley followed target");
    angle_t focused=P_TacticsFatSpread(&actor);
    for(int n=1;n<6;++n)P_TacticsFired(&actor);
    if(P_TacticsFatSpread(&actor)<=focused)I_Error("Mancubus did not alternate wide volley");
    P_TacticsRemove(&actor);
    // Exercise safe vertical motion in an actual loaded sector.
    mobj_t *player=players[0].mo,*caco=P_SpawnMobj(player->x+64*FRACUNIT,player->y,ONFLOORZ,MT_HEAD);
    caco->target=player;caco->z=caco->ceilingz-caco->height-8*FRACUNIT;
    fixed_t before=caco->z;leveltime=(leveltime+1)&~1;P_TacticsTick(caco);
    if(caco->z+caco->height>caco->ceilingz||caco->z<caco->floorz||abs(caco->z-before)>FRACUNIT)I_Error("Cacodemon tactics exceeded clearance or speed");
    P_RemoveMobj(caco);
    // Lost souls lack MF_COUNTKILL. Exercise the real decoration collision path,
    // including aggressive attack gating and a direct charge action retry.
    {
        extern mobj_t *tmthing;extern fixed_t tmx,tmy;
        extern boolean PIT_CheckThing(mobj_t*),P_CheckMissileRange(mobj_t*);
        extern void A_SkullAttack(mobj_t*);
        mobj_t *skull=P_SpawnMobj(player->x+64*FRACUNIT,player->y,ONFLOORZ,MT_SKULL);
        mobj_t torch={0};torch.flags=MF_SOLID;torch.radius=16*FRACUNIT;torch.health=1000;
        torch.x=skull->x;torch.y=skull->y;
        mobj_t *savedThing=tmthing;fixed_t savedX=tmx,savedY=tmy;
        skull->target=player;skull->flags|=MF_SKULLFLY;skull->momx=20*FRACUNIT;
        tmthing=skull;tmx=skull->x;tmy=skull->y;
        if(PIT_CheckThing(&torch)||!P_TacticsAttackBlocked(skull)||skull->flags&MF_SKULLFLY)
            I_Error("Lost soul did not recover from solid decoration");
        int aggressive=p_aggressiveai;P_SetAggressiveAI(1);
        if(P_CheckMissileRange(skull))I_Error("Aggressive AI bypassed charge recovery");
        A_SkullAttack(skull);
        if(skull->flags&MF_SKULLFLY)I_Error("Direct charge bypassed recovery");
        leveltime+=2*TICRATE;
        if(P_TacticsAttackBlocked(skull))I_Error("Charge recovery never expired");
        P_SetAdvancedTactics(0);P_TacticsChargeBlocked(skull);
        if(P_TacticsAttackBlocked(skull))I_Error("Disabled tactics changed lost soul");
        P_SetAdvancedTactics(1);P_SetAggressiveAI(aggressive);
        tmthing=savedThing;tmx=savedX;tmy=savedY;P_RemoveMobj(skull);
    }
    demoplayback=true;if(P_TacticsEnabled())I_Error("Advanced tactics changed demo behavior");demoplayback=false;
    actor.target=NULL;if(P_TacticsMove(&actor)||P_TacticsAim(&actor,&aim))I_Error("Tactics woke unaware monster");
    P_SetAdvancedTactics(0);actor.target=&target;
    if(P_TacticsAim(&actor,&aim)||P_TacticsFatSpread(&actor)!=ANG90/8)I_Error("Disabled tactics changed attacks");
    P_SetAdvancedTactics(setting);leveltime=oldtime;
    puts("Advanced tactics: bounded prediction, alternating/fixed volleys, aerial clearance and disabled/demo guards passed.");
}
static void test_pursuit_guards(void){
    extern int prndindex;
    int setting=p_persistentpursuit,random=prndindex;
    mobj_t actor={0},target={0};actor.flags=MF_COUNTKILL;actor.target=&target;
    p_persistentpursuit=0;
    if(P_PersistentPursuit(&actor))I_Error("Disabled pursuit changed movement");
    p_persistentpursuit=1;demoplayback=true;
    if(P_PersistentPursuit(&actor))I_Error("Pursuit changed demo playback");
    demoplayback=false;demorecording=true;
    if(P_PersistentPursuit(&actor))I_Error("Pursuit changed demo recording");
    demorecording=false;netgame=true;
    if(P_PersistentPursuit(&actor))I_Error("Pursuit changed network movement");
    netgame=false;actor.target=NULL;
    if(P_PersistentPursuit(&actor))I_Error("Pursuit woke an unaware monster");
    if(actor.x||actor.y||prndindex!=random)I_Error("Pursuit guard changed state or random stream");
    p_persistentpursuit=setting;
    puts("Persistent pursuit: toggle, unaware monsters, demos, network and RNG guards passed.");
}
static void test_overlap_escape(void){
    extern mobj_t *tmthing;extern fixed_t tmx,tmy;extern boolean PIT_CheckThing(mobj_t*);
    mobj_t a={0},b={0};mobj_t *previous=tmthing;
    a.flags=b.flags=MF_COUNTKILL|MF_SOLID;a.health=b.health=150;
    a.radius=b.radius=30*FRACUNIT;b.x=b.y=48*FRACUNIT;tmthing=&a;
    tmx=0;tmy=-3*FRACUNIT;if(!PIT_CheckThing(&b))I_Error("Overlapping monsters cannot separate");
    tmy=3*FRACUNIT;if(PIT_CheckThing(&b))I_Error("Overlap escape allowed a deeper overlap");
    b.x=61*FRACUNIT;tmx=3*FRACUNIT;tmy=0;if(PIT_CheckThing(&b))I_Error("Overlap escape allowed a new collision");
    b.x=48*FRACUNIT;tmx=0;tmy=-3*FRACUNIT;demoplayback=true;
    if(PIT_CheckThing(&b))I_Error("Overlap escape changed demo behavior");demoplayback=false;
    {
        extern fixed_t tmbbox[4];extern boolean PIT_CheckLine(line_t*);
        vertex_t v1={0,0},v2={0,100*FRACUNIT};line_t line={0};
        line.v1=&v1;line.v2=&v2;line.dy=100*FRACUNIT;line.slopetype=ST_VERTICAL;
        line.bbox[BOXBOTTOM]=0;line.bbox[BOXTOP]=100*FRACUNIT;
        a.x=16*FRACUNIT;a.y=50*FRACUNIT;tmx=19*FRACUNIT;tmy=a.y;
        tmbbox[BOXLEFT]=tmx-a.radius;tmbbox[BOXRIGHT]=tmx+a.radius;
        tmbbox[BOXBOTTOM]=tmy-a.radius;tmbbox[BOXTOP]=tmy+a.radius;
        if(!PIT_CheckLine(&line))I_Error("Spawn wall escape failed");
        tmx=13*FRACUNIT;if(PIT_CheckLine(&line))I_Error("Spawn wall escape moved into wall");
        tmx=-19*FRACUNIT;if(PIT_CheckLine(&line))I_Error("Spawn wall escape crossed wall");
        a.x=32*FRACUNIT;tmx=29*FRACUNIT;if(PIT_CheckLine(&line))I_Error("Spawn wall escape allowed new overlap");
    }
    {
        extern boolean P_RetreatFromDropoff(mobj_t*,fixed_t,fixed_t);
        extern fixed_t tmbbox[4],tmfloorz;
        fixed_t savedFloor=tmfloorz;
        sector_t high={0},low={0};subsector_t sub={0};
        vertex_t v1={0,0},v2={0,100*FRACUNIT};line_t line={0};line_t *edges[]={&line};
        high.linecount=1;high.lines=edges;low.floorheight=-104*FRACUNIT;
        line.v1=&v1;line.v2=&v2;line.dy=100*FRACUNIT;line.slopetype=ST_VERTICAL;
        line.frontsector=&high;line.backsector=&low;sub.sector=&high;a.subsector=&sub;
        a.x=24*FRACUNIT;a.y=50*FRACUNIT;a.z=a.floorz=tmfloorz=0;
        tmbbox[BOXLEFT]=-3*FRACUNIT;tmbbox[BOXRIGHT]=57*FRACUNIT;
        tmbbox[BOXBOTTOM]=20*FRACUNIT;tmbbox[BOXTOP]=80*FRACUNIT;
        if(!P_RetreatFromDropoff(&a,27*FRACUNIT,a.y))I_Error("Lowered lift retreat rejected");
        if(P_RetreatFromDropoff(&a,21*FRACUNIT,a.y))I_Error("Retreat allowed approach to cliff");
        if(P_RetreatFromDropoff(&a,-3*FRACUNIT,a.y))I_Error("Retreat allowed falling off cliff");
        a.x=32*FRACUNIT;if(P_RetreatFromDropoff(&a,27*FRACUNIT,a.y))I_Error("Retreat allowed new ledge overlap");
        a.x=24*FRACUNIT;demoplayback=true;
        if(P_RetreatFromDropoff(&a,27*FRACUNIT,a.y))I_Error("Retreat changed demo behavior");
        demoplayback=false;tmfloorz=savedFloor;
        puts("Lowered lift: safe retreat, cliff avoidance and demo compatibility passed.");
    }
    tmthing=previous;
    puts("Monster overlap: separation, deeper/new collisions and demo compatibility passed.");
}
static void test_fluid_monsters(void){
    if(!P_FluidEnabled())return;
    extern int p_persistentpursuit;int savedPursuit=p_persistentpursuit;p_persistentpursuit=0;
    mobjtype_t types[]={MT_POSSESSED,MT_SHOTGUY,MT_CHAINGUY,MT_WOLFSS,MT_TROOP,MT_SERGEANT,MT_SHADOWS,MT_BRUISER,MT_KNIGHT,MT_UNDEAD,MT_FATSO,MT_VILE,MT_BABY,MT_CYBORG,MT_SPIDER,MT_HEAD,MT_PAIN,MT_SKULL};
    mobj_t *player=players[0].mo;
    int original=states[S_POSS_RUN1].tics;
    for(unsigned i=0;i<sizeof(types)/sizeof(types[0]);++i)for(int duration=2;duration<=4;++duration){
        mobj_t *actor=P_SpawnMobj(player->x-256*FRACUNIT,player->y,ONFLOORZ,types[i]);
        actor->flags|=MF_NOCLIP;actor->target=player;actor->reactiontime=999;
        actor->threshold=100;actor->movecount=10;actor->movedir=0;actor->angle=0;
        fixed_t start=actor->x;
        states[S_POSS_RUN1].tics=duration;
        P_SetMobjState(actor,S_POSS_RUN1);
        fixed_t step=(fixed_t)((int64_t)actor->info->speed*FRACUNIT/duration);
        if(actor->x-start!=step)I_Error("Fluid initial step type %d duration %d",types[i],duration);
        for(int t=1;t<duration;++t)P_FluidTick(actor);
        if(actor->x-start!=step*duration||actor->movecount!=9||actor->reactiontime!=998)
            I_Error("Fluid speed or AI cadence type %d duration %d",types[i],duration);
        fixed_t end=actor->x;P_FluidTick(actor);
        if(actor->x!=end)I_Error("Fluid extra substep");
        P_SetMobjState(actor,S_POSS_RUN1);actor->movedir=8;end=actor->x;P_FluidTick(actor);
        if(actor->x!=end)I_Error("Fluid direction cancellation");
        actor->movedir=0;P_SetMobjState(actor,S_POSS_RUN1);
        P_UnsetThingPosition(actor);actor->x+=48*FRACUNIT;actor->y+=48*FRACUNIT;P_SetThingPosition(actor);end=actor->x;P_FluidTick(actor);
        if(actor->x!=end)I_Error("Fluid diagonal teleport cancellation");
        actor->movedir=0;P_SetMobjState(actor,S_POSS_RUN1);end=actor->x;
        // Use a solid decoration: overlapping living monsters intentionally separate.
        mobj_t *blocker=P_SpawnMobj(actor->x,actor->y,actor->z,MT_BARREL);
        actor->flags&=~MF_NOCLIP;P_FluidTick(actor);
        if(actor->x!=end)I_Error("Fluid collision bypass type %d duration %d delta %d z %d blockerz %d",types[i],duration,actor->x-end,actor->z/FRACUNIT,blocker->z/FRACUNIT);
        P_RemoveMobj(blocker);actor->flags|=MF_NOCLIP;P_FluidTick(actor);
        if(actor->x!=end)I_Error("Fluid blocked sequence was not cancelled");
        P_SetMobjState(actor,S_POSS_RUN1);end=actor->x;actor->health=0;P_FluidTick(actor);
        if(actor->x!=end)I_Error("Fluid death cancellation");
        if(types[i]==MT_SKULL){
            actor->health=100;actor->movedir=0;P_SetMobjState(actor,S_POSS_RUN1);
            end=actor->x;actor->flags|=MF_SKULLFLY;P_FluidTick(actor);
            if(actor->x!=end)I_Error("Fluid chase moved a charging Lost Soul");
        }
        P_RemoveMobj(actor);
    }
    states[S_POSS_RUN1].tics=original;
    {
        mobj_t *actor=P_SpawnMobj(player->x-512*FRACUNIT,player->y,ONFLOORZ,MT_POSSESSED);
        actor->flags|=MF_NOCLIP;actor->target=player;actor->reactiontime=999;
        actor->threshold=100;actor->movecount=100;actor->movedir=0;actor->angle=0;
        P_SetMobjState(actor,S_POSS_RUN1);
        for(int tic=0;tic<24;++tic){
            fixed_t x=actor->x;
            if(R_BeforeTic)R_BeforeTic();
            P_MobjThinker(actor);
            if(actor->x-x!=actor->info->speed*FRACUNIT/4)I_Error("Fluid walking paused or jumped on tic %d",tic);
#ifdef DOOM_RENDER3D
            {extern void I_TestSmoothActor(mobj_t*);I_TestSmoothActor(actor);}
#endif
        }
        if(actor->reactiontime!=992)I_Error("Fluid AI cadence changed across walking states");
        P_RemoveMobj(actor);
        puts("FluidMonsters: continuous per-tic walking across six live AI state transitions passed.");
    }
    p_persistentpursuit=savedPursuit;
    puts("FluidMonsters: 18 monster types, fractional speed, AI cadence and cancellation passed.");
}
static int observe_sound(int s,int v,int sep,int pitch,int priority,int weapon){++routed_sounds;return -1;}
static void test_map_sound_origins(void){
    int (*saved)(int,int,int,int,int,int)=S_WeaponSound;
    mobj_t fixture;
    mobj_t *player=players[0].mo;
    memset(&fixture,0,sizeof(fixture));
    fixture.x=player->x;fixture.y=player->y;fixture.z=player->z;
    /* A positional source is not an actor. Poison bytes past its prefix to
     * make accidental reads of player/target fail deterministically. */
    fixture.player=(player_t *)(size_t)1;
    fixture.target=(mobj_t *)(size_t)1;
    S_WeaponSound=observe_sound;routed_sounds=0;
    S_StartSound(&fixture,sfx_doropn);S_StopSound(&fixture);
    S_StartSound(&player->subsector->sector->soundorg,sfx_pstart);
    S_StopSound(&player->subsector->sector->soundorg);
    if(routed_sounds)I_Error("Map sound incorrectly routed as a weapon");
    S_StartSound(player,sfx_pistol);S_StopSound(player);
    if(routed_sounds!=1)I_Error("Player weapon sound routing lost");
    {
        mobj_t *rocket=P_SpawnMobj(player->x,player->y,player->z,MT_ROCKET);
        rocket->target=player;
        S_StartSound(rocket,sfx_barexp);S_StopSound(rocket);
        if(routed_sounds!=2)I_Error("Projectile weapon sound routing lost");
        P_RemoveMobj(rocket);
    }
    S_WeaponSound=saved;
    puts("Map/door sound origins and player/projectile routing passed.");
}
#ifdef DOOM_RENDER3D
static void key(evtype_t type, int value);

static int global_line=-1,global_side;
static double global_ax,global_ay,global_tx,global_ty,global_u,global_z;
static float global_depth;
static fixed_t global_startx,global_starty,global_startz;
static void global_hit_as(int line,int side,double u,double z,mobjtype_t type){
    line_t *l=&lines[line];vertex_t *a=side?l->v2:l->v1,*b=side?l->v1:l->v2;
    double tx=(double)(b->x-a->x)/FRACUNIT,ty=(double)(b->y-a->y)/FRACUNIT,len=hypot(tx,ty);tx/=len;ty/=len;
    double stand=2-P_GlobalDigDepth(line,side,(float)u,(float)z);
    mobj_t rocket={0};rocket.type=type;rocket.radius=11*FRACUNIT;rocket.subsector=R_PointInSubsector(rocket.x,rocket.y);
            rocket.floorz=rocket.subsector->sector->floorheight;rocket.ceilingz=rocket.subsector->sector->ceilingheight;rocket.height=8*FRACUNIT;
    rocket.x=(fixed_t)((a->x/(double)FRACUNIT+u*tx+ty*stand)*FRACUNIT);
    rocket.y=(fixed_t)((a->y/(double)FRACUNIT+u*ty-tx*stand)*FRACUNIT);
    rocket.z=(fixed_t)((z-4)*FRACUNIT);rocket.momx=(fixed_t)(-ty*20*FRACUNIT);rocket.momy=(fixed_t)(tx*20*FRACUNIT);
    if(!P_GlobalDigImpact(&rocket))I_Error("Global digging missed wall %d side %d",line,side);
}
static void global_hit(int line,int side,double u,double z){global_hit_as(line,side,u,z,MT_ROCKET);}
static void test_global_digging(void){
    static int last=-1,start=-1,phase=0;
    if(gamestate!=GS_LEVEL||gameaction!=ga_nothing||last==gametic)return;last=gametic;
    if(start<0)start=gametic;int t=gametic-start;player_t *p=&players[0];
    if(t==5){
        int tested=0,orientations=0;sector_t *room=p->mo->subsector->sector;
        for(int i=0;i<numlines;++i)for(int side=0;side<2;++side){
            line_t *l=&lines[i];if(l->sidenum[side]<0)continue;
            sector_t *f=side?l->backsector:l->frontsector,*b=side?l->frontsector:l->backsector;
            double len=hypot(l->dx/(double)FRACUNIT,l->dy/(double)FRACUNIT),floor=f->floorheight/(double)FRACUNIT,ceil=f->ceilingheight/(double)FRACUNIT;
            if(len<64||ceil-floor<32)continue;
            double z=(floor+ceil)*.5;
            if(b){double bf=b->floorheight/(double)FRACUNIT,bc=b->ceilingheight/(double)FRACUNIT;
                if(bf-floor>=16)z=(floor+fmin(bf,ceil))*.5;else if(ceil-bc>=16)z=(ceil+fmax(bc,floor))*.5;else continue;}
            P_GlobalDigReset();global_hit(i,side,len*.5,z);
            if(P_GlobalDigDepth(i,side,(float)(len*.5),(float)z)<=0)I_Error("Global digging damaged wrong wall %d",i);
            ++tested;orientations|=1<<((l->dx>0?1:0)+(l->dy>0?2:0));
            if(global_line<0&&!b&&f==room&&len>=96&&ceil-floor>=72){global_line=i;global_side=side;global_u=len*.5;global_z=floor+32;}
        }
        int cornerTested=0;
        for(int i=0;i<numlines&&!cornerTested;++i){line_t *a=&lines[i];if(a->backsector||!a->frontsector||hypot(a->dx/(double)FRACUNIT,a->dy/(double)FRACUNIT)<64)continue;
            for(int j=0;j<a->frontsector->linecount&&!cornerTested;++j){line_t *b=a->frontsector->lines[j];if(b==a||b->backsector||b->frontsector!=a->frontsector)continue;
                if(b->v2->x!=a->v1->x||b->v2->y!=a->v1->y)continue;
                if(fabs((double)a->dx*b->dy-(double)a->dy*b->dx)<1)continue;
                float z=(a->frontsector->floorheight/(float)FRACUNIT+a->frontsector->ceilingheight/(float)FRACUNIT)*.5f,bounds[4];
                if(a->frontsector->ceilingheight-a->frontsector->floorheight<64*FRACUNIT)continue;
                P_GlobalDigReset();global_hit(i,0,4,z);
                if(!P_GlobalDigBounds(i,0,bounds)||!P_GlobalDigBounds((int)(b-lines),0,bounds))I_Error("Blast failed to wrap connected wall corner");
                cornerTested=1;
            }
        }
        if(!cornerTested)I_Error("No corner available for wrap test");
        puts("Excavation: blast continued across a connected wall corner.");
        printf("Global excavation: %d ordinary map wall faces checked, direction mask %x\n",tested,orientations);
        if(tested<4)I_Error("Not enough ordinary walls tested");
        if(global_line<0){for(int i=0;i<numlines;++i)if(!lines[i].backsector&&hypot(lines[i].dx/(double)FRACUNIT,lines[i].dy/(double)FRACUNIT)>=128&&lines[i].frontsector->ceilingheight-lines[i].frontsector->floorheight>=80*FRACUNIT){global_line=i;global_side=0;global_u=hypot(lines[i].dx/(double)FRACUNIT,lines[i].dy/(double)FRACUNIT)*.5;global_z=lines[i].frontsector->floorheight/(double)FRACUNIT+32;break;}}
        if(global_line<0)I_Error("No test wall found");
        {
            int savedDamage=p_wall_damage;p_wall_damage=100;P_GlobalDigReset();
            global_hit(global_line,global_side,global_u,global_z);
            float normal=P_GlobalDigDepth(global_line,global_side,(float)global_u,(float)global_z);
            p_wall_damage=500;
            if(fabsf(P_GlobalDigDepth(global_line,global_side,(float)global_u,(float)global_z)-normal)>.001f)I_Error("Damage setting retroactively changed crater");
            P_GlobalDigReset();global_hit(global_line,global_side,global_u,global_z);
            float boosted=P_GlobalDigDepth(global_line,global_side,(float)global_u,(float)global_z);
            if(fabsf(boosted-normal*5)>.01f)I_Error("500 percent wall damage is not five times base: %f vs %f",boosted,normal);
            p_wall_damage=100;P_GlobalDigReset();
            for(int n=0;n<5;++n)global_hit(global_line,global_side,global_u,global_z);
            if(fabsf(P_GlobalDigDepth(global_line,global_side,(float)global_u,(float)global_z)-boosted)>.01f)I_Error("One boosted hit differs from five normal hits");
            p_wall_damage=savedDamage;P_GlobalDigReset();
            puts("Wall damage: one 500% hit equals five 100% hits; existing craters unchanged by setting.");
        }

        line_t *l=&lines[global_line];vertex_t *a=global_side?l->v2:l->v1,*b=global_side?l->v1:l->v2;
        global_ax=a->x/(double)FRACUNIT;global_ay=a->y/(double)FRACUNIT;
        double len=hypot((b->x-a->x)/(double)FRACUNIT,(b->y-a->y)/(double)FRACUNIT);
        global_tx=(b->x-a->x)/(double)FRACUNIT/len;global_ty=(b->y-a->y)/(double)FRACUNIT/len;
        P_GlobalDigReset();
        P_UnsetThingPosition(p->mo);p->mo->x=(fixed_t)((global_ax+global_u*global_tx+global_ty*72)*FRACUNIT);p->mo->y=(fixed_t)((global_ay+global_u*global_ty-global_tx*72)*FRACUNIT);
        p->mo->z=(fixed_t)((global_z-32)*FRACUNIT);P_SetThingPosition(p->mo);
        p->mo->angle=(angle_t)(atan2(global_tx,-global_ty)*(4294967296.0/(2*3.141592653589793)));
        p->mo->floorz=p->mo->subsector->sector->floorheight;p->mo->ceilingz=p->mo->subsector->sector->ceilingheight;
        global_startx=p->mo->x;global_starty=p->mo->y;global_startz=p->mo->z;
        p->cheats|=CF_GODMODE;
        I_Render3DScreenshotTo("global-before.png");
    }
    if(t==12)P_SpawnPlayerMissile(p->mo,MT_ROCKET);
    if(t==40)I_Render3DScreenshotTo("global-one-rocket.png");
    if(t==45){
        float b[4];if(!P_GlobalDigBounds(global_line,global_side,b))I_Error("Real rocket did not deform wall");

        for(int shot=0;shot<6;++shot){
            unsigned before=P_GlobalDigRevision();
            mobj_t *missile=P_SpawnMobj(p->mo->x,p->mo->y,(fixed_t)((global_z-4)*FRACUNIT),MT_ROCKET);
            missile->target=p->mo;missile->momx=(fixed_t)(-global_ty*20*FRACUNIT);missile->momy=(fixed_t)(global_tx*20*FRACUNIT);
            for(int step=0;step<20&&(missile->flags&MF_MISSILE);++step)P_XYMovement(missile);
            P_RemoveMobj(missile);
            if(P_GlobalDigRevision()==before)I_Error("Repeated actual rocket failed to deepen cavity: %d",shot);
        }
        // Rocket knockback is unrelated to the geometry clearance check.
        P_UnsetThingPosition(p->mo);p->mo->x=global_startx;p->mo->y=global_starty;p->mo->z=global_startz;
        p->mo->momx=p->mo->momy=p->mo->momz=0;P_SetThingPosition(p->mo);
        p->mo->floorz=p->mo->subsector->sector->floorheight;p->mo->ceilingz=p->mo->subsector->sector->ceilingheight;
        // Excavate a body-sized recess with many individually small hits.
        for(int n=0;n<18;++n)for(int u=-24;u<=24;u+=16)for(int z=-24;z<=24;z+=16)global_hit(global_line,global_side,global_u+u,global_z+z);
        mobj_t probe=*p->mo;probe.radius=16*FRACUNIT;probe.height=56*FRACUNIT;probe.z=(fixed_t)((global_z-32)*FRACUNIT);
        fixed_t x=(fixed_t)((global_ax+global_u*global_tx-global_ty*8)*FRACUNIT),y=(fixed_t)((global_ay+global_u*global_ty+global_tx*8)*FRACUNIT);
        if(!P_GlobalDigFit(global_line,global_side,&probe,x,y))I_Error("Excavated recess does not fit player");
        fixed_t deepx=(fixed_t)((global_ax+global_u*global_tx-global_ty*72)*FRACUNIT),deepy=(fixed_t)((global_ay+global_u*global_ty+global_tx*72)*FRACUNIT);int owner;
        if(P_GlobalDigPosition(&probe,deepx,deepy,&owner))I_Error("Excavated back wall does not block");
        global_depth=P_GlobalDigDepth(global_line,global_side,(float)global_u,(float)global_z);
        {extern int p_breakablewalls;float bounds[4];
         p_breakablewalls=0;
         if(P_GlobalDigEnabled()||P_GlobalDigBounds(global_line,global_side,bounds))I_Error("Disabled excavation still visible");
         p_breakablewalls=1;
         if(!P_GlobalDigBounds(global_line,global_side,bounds)||fabsf(global_depth-P_GlobalDigDepth(global_line,global_side,(float)global_u,(float)global_z))>.001f)I_Error("Toggle lost damage");}
        G_SaveGame(5,"Global excavation test");phase=1;
    }
    if(t==60&&phase==1){I_Render3DScreenshotTo("global-damaged.png");P_GlobalDigReset();G_LoadGame("doomsav5.dsg");phase=2;}
    if(t==80&&phase==2){if(fabsf(global_depth-P_GlobalDigDepth(global_line,global_side,(float)global_u,(float)global_z))>.001f)I_Error("Global excavation save/load mismatch");I_Render3DScreenshotTo("global-restored.png");puts("Global excavation: wall directions, actual rocket, body clearance, solid back wall and save/load passed.");phase=3;}
    if(t>85&&phase==3){
        for(int d=-64;d<=8;d+=4){fixed_t x=(fixed_t)((global_ax+global_u*global_tx-global_ty*d)*FRACUNIT),y=(fixed_t)((global_ay+global_u*global_ty+global_tx*d)*FRACUNIT);
            if(!P_TryMove(p->mo,x,y))I_Error("Actual movement into recess blocked at depth %d",d);
        }
        puts("Global excavation: player walked across original wall plane into saved cavity.");I_Quit();
    }
    if(t>200)I_Error("Global excavation test timeout");
}
static void test_breaches(void){
    static int phase=0,line=-1,exitRoom=-1,captureTic=0,doorSector=-1;static float u,z,depth;static double ax,ay,tx,ty;
    if(gamestate!=GS_LEVEL||gameaction!=ga_nothing||gametic<12)return;
    mobj_t *player=players[0].mo;
    if(!phase){
        p_throughwalls=1;
        int doorTest=getenv("DOOM_TEST_DOOR_BREACHES")!=NULL,thickTest=getenv("DOOM_TEST_THICK_BREACHES")!=NULL;
        p_breachdoors=doorTest;p_deeperdig=getenv("DOOM_TEST_DEEPER_DIG")!=NULL;
        for(int i=0;i<numlines&&line<0;++i){line_t *l=&lines[i];if(!l->frontsector)continue;
            if(doorTest){if(!l->backsector||l->backsector->ceilingheight!=l->backsector->floorheight)continue;}
            else if(l->backsector)continue;
            double len=hypot(l->dx/(double)FRACUNIT,l->dy/(double)FRACUNIT);
            if(len<96||l->frontsector->ceilingheight-l->frontsector->floorheight<(doorTest?64:80)*FRACUNIT)continue;
            P_GlobalDigReset();float center=l->frontsector->floorheight/(float)FRACUNIT+36;
            global_hit(i,0,len*.5,center);
            float d=P_GlobalDigBreachLimit(i,0,(float)(len*.5),center);
            if(d<4||d>P_GlobalDigMaxDepth()||(thickTest&&d<(atoi(getenv("DOOM_TEST_THICK_BREACHES"))>1?atoi(getenv("DOOM_TEST_THICK_BREACHES")):128)))continue;
            int room=P_GlobalDigBreachSector(i,0,0,-l->dy/(float)FRACUNIT,l->dx/(float)FRACUNIT);
            if(room<0||abs(sectors[room].floorheight-l->frontsector->floorheight)>24*FRACUNIT||sectors[room].ceilingheight<l->frontsector->floorheight+(doorTest?64:80)*FRACUNIT)continue;
            line=i;u=(float)(len*.5);z=center;depth=d;exitRoom=room;doorSector=doorTest?(int)(l->backsector-sectors):-1;
            ax=l->v1->x/(double)FRACUNIT;ay=l->v1->y/(double)FRACUNIT;tx=l->dx/(double)FRACUNIT/len;ty=l->dy/(double)FRACUNIT/len;
        }
        if(line<0)I_Error("No finite wall slab available for breach test");
        printf("Breach fixture: line %d, thickness %.2f, exit sector %d\n",line,depth,exitRoom);
        if(doorSector>=0){
            lines[line].special=26; // Blue-key manual door: the breach must bypass the lock only when enabled.
            for(int k=0;k<NUMCARDS;++k)players[0].cards[k]=false;
            P_UseSpecialLine(player,&lines[line],0);
            if(sectors[doorSector].specialdata)I_Error("Locked door unexpectedly opened without key");
            puts("Locked-door fixture: normal use rejected without key.");
        }
        if(P_GlobalDigBreachMargin(line,0,u,z)>0)I_Error("One small hit breached wall prematurely");
        for(int n=0;n<(p_deeperdig?640:thickTest?64:24);++n){
            for(int v=-32;v<=32;v+=16)for(int h=-32;h<=32;h+=16)global_hit(line,0,u+v,z+h);
            if(thickTest&&depth>=256&&n==12){
                float current=P_GlobalDigDepth(line,0,u,z);
                if(current<=80||current>=depth)I_Error("Deep partial-crater fixture out of range: %f",current);
                mobj_t *shot=P_SpawnMobj((fixed_t)((ax+u*tx-ty*40)*FRACUNIT),(fixed_t)((ay+u*ty+tx*40)*FRACUNIT),(fixed_t)((z-4)*FRACUNIT),MT_ROCKET);
                shot->target=player;shot->momx=(fixed_t)(-ty*20*FRACUNIT);shot->momy=(fixed_t)(tx*20*FRACUNIT);
                unsigned before=P_GlobalDigRevision();
                for(int step=0;step<20&&(shot->flags&MF_MISSILE);++step)P_XYMovement(shot);
                if((shot->flags&MF_MISSILE)||P_GlobalDigRevision()==before)I_Error("Deep partial wall failed to stop and receive rocket impact");
                P_RemoveMobj(shot);printf("Deep partial wall at %.1f units stopped and received real rocket impact.\n",current);
            }
        }
        float x=(float)(ax+u*tx),y=(float)(ay+u*ty);
        if(!P_GlobalDigBreachRay(line,x,y,z,(float)-ty,(float)tx,0))I_Error("Fully excavated wall does not pass shot");
        if(P_GlobalDigBreachRay(line,x+tx*70,y+ty*70,z,(float)-ty,(float)tx,0))I_Error("Shot escaped outside aperture");
        if(p_deeperdig&&depth>256){
            p_deeperdig=0;
            if(P_GlobalDigBreachRay(line,x,y,z,(float)-ty,(float)tx,0))I_Error("Deeper toggle off still opens thick wall");
            p_deeperdig=1;
            if(!P_GlobalDigBreachRay(line,x,y,z,(float)-ty,(float)tx,0))I_Error("Deeper toggle lost stored damage");
            puts("Deeper digging toggle restores standard limits and preserves stored damage.");
        }
        p_throughwalls=0;p_breachdoors=0;
        if(P_GlobalDigBreachRay(line,x,y,z,(float)-ty,(float)tx,0))I_Error("Breach toggle off still passes shot");
        p_throughwalls=doorTest?0:1;p_breachdoors=doorTest;
        P_UnsetThingPosition(player);player->x=(fixed_t)((x+ty*40)*FRACUNIT);player->y=(fixed_t)((y-tx*40)*FRACUNIT);player->z=(fixed_t)((z-36)*FRACUNIT);P_SetThingPosition(player);
        player->floorz=player->subsector->sector->floorheight;player->ceilingz=player->subsector->sector->ceilingheight;players[0].viewz=player->z+41*FRACUNIT;
        player->angle=(angle_t)(atan2(tx,-ty)*(4294967296.0/(2*3.141592653589793)));players[0].cheats|=CF_GODMODE;
        mobj_t *target=P_SpawnMobj((fixed_t)((x-ty*(depth+36))*FRACUNIT),(fixed_t)((y+tx*(depth+36))*FRACUNIT),player->z,MT_TROOP);
        target->health=1000;target->flags&=~MF_COUNTKILL;
        if(!P_CheckSight(player,target))I_Error("Sight failed through breach");
        P_LineAttack(player,player->angle,(fixed_t)((depth+128)*FRACUNIT),0,10);
        if(target->health>=1000)I_Error("Hitscan failed through breach");
        P_RemoveMobj(target);
        mobj_t *rocket=P_SpawnMobj(player->x,player->y,player->z+32*FRACUNIT,MT_ROCKET);rocket->target=player;rocket->momx=(fixed_t)(-ty*10*FRACUNIT);rocket->momy=(fixed_t)(tx*10*FRACUNIT);
        for(int n=0;n<(int)((depth+65)/10);++n)P_XYMovement(rocket);
        if(!(rocket->flags&MF_MISSILE))I_Error("Rocket blocked crossing breach");
        P_RemoveMobj(rocket);
        if(doorSector>=0){
            fixed_t old=sectors[doorSector].ceilingheight;
            float margin=P_GlobalDigDepth(line,0,u+35,z);
            sectors[doorSector].ceilingheight+=16*FRACUNIT;
            if(fabsf(P_GlobalDigDepth(line,0,u+35,z+16)-margin)>.01f)I_Error("Breach does not follow moving door");
            if(!P_GlobalDigBreachRay(line,x,y,z+16,(float)-ty,(float)tx,0))I_Error("Raised door hole blocks shot");
            sectors[doorSector].ceilingheight=old;
            puts("Door breach follows ceiling movement and returns when closed.");
        }
        I_Render3DScreenshotTo("breach-front.png");G_SaveGame(5,"Breach passage test");phase=1;return;
    }
    if(phase==1){P_GlobalDigReset();G_LoadGame("doomsav5.dsg");phase=2;return;}
    if(phase==2){
        if(!P_GlobalDigBreachRay(line,(float)(ax+u*tx),(float)(ay+u*ty),z,(float)-ty,(float)tx,0))I_Error("Breach save/load failed");
        for(int d=-36;d<depth+24;d+=2){fixed_t x=(fixed_t)((ax+u*tx-ty*d)*FRACUNIT),y=(fixed_t)((ay+u*ty+tx*d)*FRACUNIT);if(!P_TryMove(player,x,y))I_Error("Player blocked in breach at %d",d);}
        if(doorSector>=0){
            fixed_t old=sectors[doorSector].ceilingheight;
            if(!P_TryMove(player,(fixed_t)((ax+u*tx-ty*depth*.5)*FRACUNIT),(fixed_t)((ay+u*ty+tx*depth*.5)*FRACUNIT)))I_Error("Cannot stand inside breached door");
            sectors[doorSector].ceilingheight+=8*FRACUNIT;P_ChangeSector(&sectors[doorSector],false);
            if(player->ceilingz-player->floorz<player->height)I_Error("Moving breached door crushed clear passage");
            sectors[doorSector].ceilingheight=old;P_ChangeSector(&sectors[doorSector],false);
            if(player->ceilingz-player->floorz<player->height)I_Error("Closed breached door loses clearance");
            if(!P_TryMove(player,(fixed_t)((ax+u*tx-ty*(depth+20))*FRACUNIT),(fixed_t)((ay+u*ty+tx*(depth+20))*FRACUNIT)))I_Error("Cannot leave breached door");
        }
        player->angle+=ANG180;captureTic=gametic+4;phase=3;return;
    }
    if(phase==3){player->angle=R_PointToAngle2(player->x,player->y,(fixed_t)((ax+u*tx)*FRACUNIT),(fixed_t)((ay+u*ty)*FRACUNIT));if(gametic<captureTic)return;I_Render3DScreenshotTo("breach-back.png");captureTic=gametic+4;phase=4;return;}
    if(phase==4){
        if(gametic<captureTic)return;
        for(int d=(int)depth+20;d>=-36;d-=2){fixed_t x=(fixed_t)((ax+u*tx-ty*d)*FRACUNIT),y=(fixed_t)((ay+u*ty+tx*d)*FRACUNIT);if(!P_TryMove(player,x,y))I_Error("Reverse passage blocked at %d",d);}
        puts("Breach: partial hits, aperture, toggle, sight, hitscan, rocket, save/load and two-way player passage passed.");I_Quit();
    }
}
static void test_digging(void){
    static int last=-1,phase=0,begun=-1,finish=0;
    static long savedShape;
    if(gamestate!=GS_LEVEL||gameaction!=ga_nothing)return;
    if(last==gametic)return;last=gametic;
    if(begun<0)begun=gametic;
    int t=gametic-begun;player_t *p=&players[0];
    if(t==10){
        if(P_TryMove(p->mo,336*FRACUNIT,320*FRACUNIT))I_Error("Digging: intact wall was traversable");
        I_Render3DScreenshotTo("dig-before.png");
    }
    // Small excavation requires aiming around the rim, rather than
    // assuming a centerline shot always makes a player-sized opening.
    if(t>=30&&phase==0&&t%12==6){
        extern float tourpitch;extern boolean freeaim;
        float oldPitch=tourpitch;boolean oldFree=freeaim;angle_t oldAngle=p->mo->angle;
        int n=(t-30)/12;int yaw[5]={0,-1,1,0,0};float pitch[5]={0,0,0,.24f,-.24f};
        p->mo->angle=(angle_t)(yaw[n%5]*(ANG45/4));tourpitch=pitch[n%5];freeaim=true;
        P_SpawnPlayerMissile(p->mo,MT_ROCKET);--p->ammo[am_misl];
        p->mo->angle=oldAngle;tourpitch=oldPitch;freeaim=oldFree;
    }
    if(t==50)I_Render3DScreenshotTo("dig-first-impact.png");
    if(t>30&&phase==0){
        P_TryMove(p->mo,p->mo->x+4*FRACUNIT,320*FRACUNIT);
        if(p->mo->x>=816*FRACUNIT){
            key(ev_keyup,KEY_RCTRL);p->cmd.buttons=0;p->ammo[am_misl]=0;
            for(thinker_t *th=thinkercap.next,*next;th!=&thinkercap;th=next){
                next=th->next;
                if(th->function.acp1==(actionf_p1)P_MobjThinker){mobj_t *m=(mobj_t*)th;if(m->type==MT_ROCKET&&(m->flags&MF_MISSILE))P_RemoveMobj(m);}
            }
            finish=t;phase=1;
            I_Render3DScreenshotTo("dig-through.png");
            savedShape=0;
            for(int i=0;i<numsectors;++i)if(sectors[i].tag==19001)savedShape+=(sectors[i].ceilingheight-sectors[i].floorheight)/FRACUNIT;
            if(savedShape<2000)I_Error("Digging: no meaningful excavation");
            printf("Digging: walked through 384 units of concrete, excavated height sum %ld\n",savedShape);
            G_SaveGame(5,"Digging prototype test");
        }
    }
    if(phase==1&&t>finish+15){
        for(int i=0;i<numsectors;++i)if(sectors[i].tag==19001)sectors[i].floorheight=sectors[i].ceilingheight=64*FRACUNIT;
        G_LoadGame("doomsav5.dsg");phase=2;
    }else if(phase==2&&t>finish+30){
        long shape=0;
        for(int i=0;i<numsectors;++i)if(sectors[i].tag==19001)shape+=(sectors[i].ceilingheight-sectors[i].floorheight)/FRACUNIT;
        if(shape!=savedShape||p->mo->x<816*FRACUNIT)I_Error("Digging: geometry/save position not restored: %ld vs %ld, x=%d",shape,savedShape,p->mo->x/FRACUNIT);
        // Walk back through the saved tunnel; solid material must stay solid.
        for(int x=816;x>=160;x-=4)if(!P_TryMove(p->mo,x*FRACUNIT,320*FRACUNIT))I_Error("Digging: saved tunnel blocked at %d",x);
        if(P_TryMove(p->mo,512*FRACUNIT,128*FRACUNIT))I_Error("Digging: untouched concrete became traversable");
        I_Render3DScreenshotTo("dig-restored.png");phase=3;finish=t;
        puts("Digging: real rocket impacts, tunnel traversal, intact-material collision and save/load passed.");
    }else if(phase==3&&t>finish+5)I_Quit();
    if(t>1800)I_Error("Digging: could not reach destination, x=%d",p->mo->x/FRACUNIT);
}
static void test_surfaces(void){
    static int phase;static mobj_t *player;static float x,y;static int sector;static float savedFloor,savedCeil;
    if(gamestate!=GS_LEVEL||gametic<5)return;
    if(!phase){
        player=players[0].mo;players[0].cheats|=CF_GODMODE;x=player->x/(float)FRACUNIT;y=player->y/(float)FRACUNIT;sector=(int)(player->subsector->sector-sectors);
        // Actual missile floor/ceiling collision: fireball chips stay much weaker
        // and must not leak their strength into subsequent rocket impacts.
        extern void P_ZMovement(mobj_t*);
        const mobjtype_t chipTypes[]={MT_FATSHOT,MT_TROOPSHOT,MT_HEADSHOT,MT_BRUISERSHOT,MT_ARACHPLAZ,MT_TRACER};
        p_monster_surface_damage=1;
        for(int type=0;type<6;++type)for(int c=0;c<2;++c){
            float depths[2];
            for(int kind=0;kind<2;++kind){
                P_GlobalDigReset();
                mobj_t *shot=P_SpawnMobj(player->x,player->y,c?player->ceilingz-16*FRACUNIT:player->floorz+8*FRACUNIT,kind?MT_ROCKET:chipTypes[type]);
                shot->target=player;shot->momz=(c?20:-20)*FRACUNIT;P_ZMovement(shot);
                depths[kind]=P_GlobalDigFlatDepth(sector,c,x,y);P_RemoveMobj(shot);
            }
            if(depths[0]<=0||fabsf(depths[0]*8-depths[1])>.01f)I_Error("Mancubus crater strength mismatch %f / %f",depths[0],depths[1]);
        }
        int chipWall=-1;float chipU=0,chipZ=0;
        for(int i=0;i<numlines;++i)if(!lines[i].backsector&&lines[i].frontsector&&lines[i].sidenum[0]>=0){
            float len=hypotf(lines[i].dx/(float)FRACUNIT,lines[i].dy/(float)FRACUNIT);
            sector_t *room=lines[i].frontsector;
            if(len<96||room->ceilingheight-room->floorheight<96*FRACUNIT)continue;
            chipWall=i;chipU=len*.5f;chipZ=(room->floorheight+room->ceilingheight)/(2.f*FRACUNIT);break;
        }
        if(chipWall<0)I_Error("No wall for monster chip test");
        for(int type=0;type<6;++type){
            P_GlobalDigReset();global_hit_as(chipWall,0,chipU,chipZ,chipTypes[type]);
            float chip=P_GlobalDigDepth(chipWall,0,chipU,chipZ);
            P_GlobalDigReset();global_hit(chipWall,0,chipU,chipZ);
            float rocket=P_GlobalDigDepth(chipWall,0,chipU,chipZ);
            if(chip<=0||fabsf(chip*8-rocket)>.01f)I_Error("Monster wall chip ratio invalid %f / %f",chip,rocket);
        }
        // Exercise real player hitscan dispatch, including repeated hits and toggle.
        P_GlobalDigReset();p_player_surface_damage=1;
        line_t *wall=&lines[chipWall];float dx=wall->dx/(float)FRACUNIT,dy=wall->dy/(float)FRACUNIT,len=hypotf(dx,dy);dx/=len;dy/=len;
        fixed_t hx=(fixed_t)(wall->v1->x+chipU*dx*FRACUNIT),hy=(fixed_t)(wall->v1->y+chipU*dy*FRACUNIT);
        player_t chipPlayer=players[0];mobj_t shooter=*player;shooter.player=&chipPlayer;chipPlayer.mo=&shooter;chipPlayer.readyweapon=wp_pistol;
        shooter.x=hx+(fixed_t)(dy*16*FRACUNIT);shooter.y=hy-(fixed_t)(dx*16*FRACUNIT);
        shooter.z=(fixed_t)(chipZ*FRACUNIT)-shooter.height/2-8*FRACUNIT;chipPlayer.viewz=(fixed_t)(chipZ*FRACUNIT);
        shooter.subsector=R_PointInSubsector(shooter.x,shooter.y);
        angle_t toward=R_PointToAngle2(shooter.x,shooter.y,hx,hy);
        P_LineAttack(&shooter,toward,128*FRACUNIT,0,5);
        float firstChip=P_GlobalDigDepth(chipWall,0,chipU,chipZ);
        if(firstChip<=0||firstChip>.1f)I_Error("Player bullet failed or too strong: %f",firstChip);
        if(P_GlobalDigDepth(chipWall,0,chipU+12,chipZ)!=0)I_Error("Bullet chip footprint too wide");
        P_LineAttack(&shooter,toward,128*FRACUNIT,0,5);
        if(P_GlobalDigDepth(chipWall,0,chipU,chipZ)<=firstChip)I_Error("Repeated bullets did not accumulate");
        p_player_surface_damage=0;unsigned unchanged=P_GlobalDigRevision();P_LineAttack(&shooter,toward,128*FRACUNIT,0,5);
        if(unchanged!=P_GlobalDigRevision())I_Error("Disabled player surface damage carved wall");
        p_player_surface_damage=1;chipPlayer.readyweapon=wp_fist;P_LineAttack(&shooter,toward,128*FRACUNIT,0,5);
        if(unchanged!=P_GlobalDigRevision())I_Error("Melee carved wall");
        for(int kind=0;kind<2;++kind)for(int c=0;c<2;++c){
            P_GlobalDigReset();mobj_t *shot=P_SpawnMobj(player->x,player->y,c?player->ceilingz-16*FRACUNIT:player->floorz+8*FRACUNIT,kind?MT_BFG:MT_PLASMA);
            shot->target=player;shot->momz=(c?20:-20)*FRACUNIT;P_ZMovement(shot);
            float d=P_GlobalDigFlatDepth(sector,c,x,y);
            if(d<=0||(kind?d<4:d>1))I_Error("Player projectile chip invalid %f",d);
            if(!kind){
                if(P_GlobalDigFlatDepth(sector,c,x+16,y)!=0)I_Error("Plasma chip footprint too wide");
                int bytes=P_GlobalDigSaveSize();unsigned char *saved=malloc(bytes);P_GlobalDigSave(saved);P_GlobalDigReset();P_GlobalDigLoad(saved,bytes);free(saved);
                if(fabsf(P_GlobalDigFlatDepth(sector,c,x,y)-d)>.001f||P_GlobalDigFlatDepth(sector,c,x+16,y)!=0)I_Error("Chip profile save/load mismatch");
            }
            P_RemoveMobj(shot);
        }
        puts("Player hitscan accumulation, toggle, melee exclusion and plasma/BFG surface impacts passed.");
        P_GlobalDigReset();p_monster_surface_damage=0;
        unsigned chipRevision=P_GlobalDigRevision();
        for(int type=0;type<6;++type){mobj_t shot=*player;shot.type=chipTypes[type];P_GlobalDigFlatImpact(&shot,0);P_GlobalDigImpact(&shot);}
        if(P_GlobalDigRevision()!=chipRevision)I_Error("Disabled monster damage changed surfaces");
        p_monster_surface_damage=1;
        puts("All six monster projectile types: one eighth rocket strength and disabled toggle passed.");
        int savedDeep=p_deeperdig;p_deeperdig=1;
        for(int c=0;c<2;++c)for(int n=0;n<40;++n)for(int u=-16;u<=16;u+=16)for(int v=-16;v<=16;v+=16){
            mobj_t shot=*player;shot.type=MT_ROCKET;shot.x+=u*FRACUNIT;shot.y+=v*FRACUNIT;
            P_GlobalDigFlatImpact(&shot,c);P_GlobalDigImpact(&shot);
        }
        fixed_t cavityFloor=sectors[sector].floorheight,cavityCeil=sectors[sector].ceilingheight;
        P_GlobalDigFlatHeights(player,player->x,player->y,sector,&cavityFloor,&cavityCeil);
        if(cavityFloor>sectors[sector].floorheight-56*FRACUNIT||cavityCeil<sectors[sector].ceilingheight+56*FRACUNIT)I_Error("Deep surfaces did not create usable player space");
        fixed_t originalZ=player->z;player->z=cavityFloor;
        if(!P_CheckPosition(player,player->x,player->y))I_Error("Deep floor cavity blocked player");
        player->z=originalZ;p_deeperdig=savedDeep;P_GlobalDigReset();
        puts("Deep floor/ceiling cavities provide player-sized collision space.");
        // Exercise the actual barrel explosion action, including the master toggle.
        mobj_t *barrel=P_SpawnMobj(player->x,player->y,player->floorz,MT_BARREL);
        barrel->target=player;
        P_GlobalDigReset();
        P_SetMobjState(barrel,S_BEXP4);
        float barrelDepth=P_GlobalDigFlatDepth(sector,0,x,y);
        if(barrelDepth<=0)I_Error("Barrel explosion did not crater nearby floor");
        P_RemoveMobj(barrel);P_GlobalDigReset();
        extern int p_breakablewalls;int savedBreakable=p_breakablewalls;p_breakablewalls=0;
        barrel=P_SpawnMobj(player->x,player->y,player->floorz,MT_BARREL);
        unsigned barrelRevision=P_GlobalDigRevision();P_SetMobjState(barrel,S_BEXP4);
        if(P_GlobalDigRevision()!=barrelRevision)I_Error("Disabled destruction still craters barrel explosion");
        P_RemoveMobj(barrel);p_breakablewalls=savedBreakable;
        puts("Barrel explosion action: floor crater and disabled toggle passed.");
        // Actor-contact explosions must damage nearby floors, not remote ones.
        mobj_t splash=*player;splash.type=MT_ROCKET;splash.height=8*FRACUNIT;splash.z=player->floorz+20*FRACUNIT;
        P_GlobalDigMonsterContact(&splash,player->x,player->y);P_GlobalDigImpact(&splash);
        float nearDepth=P_GlobalDigFlatDepth(sector,0,x,y);
        unsigned floorVersion=P_GlobalDigFlatRevision(sector,0);
        mobj_t ceilingShot=splash;P_GlobalDigFlatImpact(&ceilingShot,1);P_GlobalDigImpact(&ceilingShot);
        if(P_GlobalDigFlatRevision(sector,0)!=floorVersion)I_Error("Ceiling impact invalidated floor cache");
        float farArea[4]={x+1024,x+1056,y+1024,y+1056},patch[4];
        if(P_GlobalDigFlatPatch(sector,0,farArea,patch))I_Error("Crater invalidated distant BSP leaf");
        if(nearDepth<=0||nearDepth>4.61f)I_Error("Monster splash missed nearby floor");
        P_GlobalDigReset();splash.z=player->floorz+80*FRACUNIT;
        P_GlobalDigMonsterContact(&splash,player->x,player->y);P_GlobalDigImpact(&splash);
        if(P_GlobalDigFlatDepth(sector,0,x,y)>0)I_Error("Monster splash reached remote floor");
        P_GlobalDigReset();
        int splashWall=0;
        for(int i=0;i<numlines&&!splashWall;++i){line_t *l=&lines[i];if(l->backsector||!l->frontsector)continue;
            float len=hypotf(l->dx/(float)FRACUNIT,l->dy/(float)FRACUNIT);if(len<80)continue;
            float tx=l->dx/(float)FRACUNIT/len,ty=l->dy/(float)FRACUNIT/len;
            splash.x=(l->v1->x+l->v2->x)/2+(fixed_t)(ty*16*FRACUNIT);splash.y=(l->v1->y+l->v2->y)/2-(fixed_t)(tx*16*FRACUNIT);
            if(R_PointInSubsector(splash.x,splash.y)->sector!=l->frontsector)continue;
            splash.z=l->frontsector->floorheight+28*FRACUNIT;
            P_GlobalDigMonsterContact(&splash,splash.x,splash.y);P_GlobalDigImpact(&splash);
            if(P_GlobalDigDepth(i,0,len*.5f,splash.z/(float)FRACUNIT+4)<=0)I_Error("Monster splash missed nearby wall");
            P_GlobalDigReset();
            barrel=P_SpawnMobj(splash.x,splash.y,splash.z+4*FRACUNIT-mobjinfo[MT_BARREL].height/2,MT_BARREL);
            P_SetMobjState(barrel,S_BEXP4);
            if(P_GlobalDigDepth(i,0,len*.5f,splash.z/(float)FRACUNIT+4)<=0)I_Error("Barrel explosion missed nearby wall");
            P_RemoveMobj(barrel);
            ++splashWall;
        }
        if(!splashWall)I_Error("No monster wall splash tested");P_GlobalDigReset();
        int doors=0;
        for(int i=0;i<numlines&&!doors;++i){line_t *l=&lines[i];if(!l->frontsector||!l->backsector||l->frontsector->ceilingheight-l->backsector->ceilingheight<40*FRACUNIT)continue;
            float len=hypotf(l->dx/(float)FRACUNIT,l->dy/(float)FRACUNIT);if(len<48)continue;
            float h=l->backsector->ceilingheight/(float)FRACUNIT+16;
            global_hit(i,0,len*.5f,h);float depth=P_GlobalDigDepth(i,0,len*.5f,h);if(depth<=0)continue;
            l->backsector->ceilingheight+=7*FRACUNIT;
            if(fabsf(depth-P_GlobalDigDepth(i,0,len*.5f,h+7))>.001f)I_Error("Door crater failed to follow ceiling");
            int size=P_GlobalDigSaveSize();unsigned char *buf=malloc(size);P_GlobalDigSave(buf);P_GlobalDigReset();P_GlobalDigLoad(buf,size);free(buf);
            l->backsector->ceilingheight-=7*FRACUNIT;
            if(fabsf(depth-P_GlobalDigDepth(i,0,len*.5f,h))>.001f)I_Error("Door anchor save/load mismatch");++doors;
        }
        if(!doors)I_Error("No door attachment tested");
        P_GlobalDigReset();puts("Monster splash near/far floor and moving door save/load passed.");
        extern void P_ZMovement(mobj_t*);
        for(int ceiling=0;ceiling<2;++ceiling){
            mobj_t *rocket=P_SpawnMobj(player->x,player->y,ceiling?player->ceilingz-16*FRACUNIT:player->floorz+8*FRACUNIT,MT_ROCKET);
            rocket->target=player;rocket->momz=(ceiling?20:-20)*FRACUNIT;P_ZMovement(rocket);
            float depth=P_GlobalDigFlatDepth(sector,ceiling,x,y);
            if(depth<=0||depth>4.61f)I_Error("First flat impact depth invalid %f",depth);
            P_RemoveMobj(rocket);
        }
        // Widen the crater enough for the player's complete footprint.
        for(int c=0;c<2;++c)for(int n=0;n<8;++n)for(int u=-16;u<=16;u+=16)for(int v=-16;v<=16;v+=16){
            mobj_t rocket=*player;rocket.type=MT_ROCKET;rocket.x+=(u*FRACUNIT);rocket.y+=(v*FRACUNIT);
            P_GlobalDigFlatImpact(&rocket,c);P_GlobalDigImpact(&rocket);
        }
        int originalFlat=sectors[sector].floorpic;sectors[sector].floorpic=R_FlatNumForName("NUKAGE1");
        unsigned beforeLiquid=P_GlobalDigRevision();mobj_t liquidShot=*player;liquidShot.type=MT_ROCKET;
        P_GlobalDigFlatImpact(&liquidShot,0);P_GlobalDigImpact(&liquidShot);
        float liquidArea[4]={x-32,x+32,y-32,y+32},liquidBounds[4];
        if(P_GlobalDigRevision()!=beforeLiquid||P_GlobalDigFlatDepth(sector,0,x,y)!=0||P_GlobalDigFlatPatch(sector,0,liquidArea,liquidBounds))I_Error("Liquid retained concrete excavation");
        sectors[sector].floorpic=originalFlat;
        puts("Liquid surface exclusion and old-crater suppression passed.");
        savedFloor=P_GlobalDigFlatDepth(sector,0,x,y);savedCeil=P_GlobalDigFlatDepth(sector,1,x,y);
        if(savedFloor>16.01f||savedCeil>32.01f)I_Error("Surface depth limit exceeded");
        P_GlobalDigRefreshHeights(player);
        if(player->floorz>=sectors[sector].floorheight||player->ceilingz<=sectors[sector].ceilingheight)I_Error("Flat excavation collision did not change");
        extern int p_breakablewalls;p_breakablewalls=0;P_GlobalDigRefreshHeights(player);
        if(player->floorz!=sectors[sector].floorheight||player->ceilingz!=sectors[sector].ceilingheight)I_Error("Disabled flat collision not restored");
        p_breakablewalls=1;
        int bytes=P_GlobalDigSaveSize();unsigned char *data=malloc(bytes);P_GlobalDigSave(data);P_GlobalDigReset();P_GlobalDigLoad(data,bytes);free(data);
        if(fabsf(savedFloor-P_GlobalDigFlatDepth(sector,0,x,y))>.001f||fabsf(savedCeil-P_GlobalDigFlatDepth(sector,1,x,y))>.001f)I_Error("Flat save/load mismatch");
        int limits=0;for(int i=0;i<numlines;++i)for(int side=0;side<2;++side){if(lines[i].sidenum[side]<0)continue;
            float len=hypotf((lines[i].v2->x-lines[i].v1->x)/(float)FRACUNIT,(lines[i].v2->y-lines[i].v1->y)/(float)FRACUNIT);
            float limit=P_GlobalDigWallLimit(i,side,len*.5f);if(limit<0||limit>64)I_Error("Invalid wall thickness");if(limit<63.9f)++limits;
        }
        if(!limits)I_Error("No thin wall detected on test map");
        printf("Surfaces: real floor/ceiling rockets, collision, toggle, save/load, depth limits; %d thin wall sides detected.\n",limits);
        I_Render3DLook(10000);phase=1;return;
    }
    if(phase==1){I_Render3DScreenshotTo("floor-crater.png");phase=2;return;}
    if(phase==2){I_Render3DLook(-20000);phase=3;return;}
    if(phase==3){I_Render3DScreenshotTo("ceiling-crater.png");phase=4;return;}
    if(phase==4){
        int found=0;
        for(int i=0;i<numlines&&!found;++i){line_t *l=&lines[i];if(l->backsector||!l->frontsector)continue;
            double tx=l->dx/(double)FRACUNIT,ty=l->dy/(double)FRACUNIT,len=hypot(tx,ty);if(len<96)continue;tx/=len;ty/=len;
            sector_t *room=l->frontsector;if(room->ceilingheight-room->floorheight<80*FRACUNIT)continue;
            int neighbor=0;for(int j=0;j<room->linecount;++j){line_t *b=room->lines[j];if(b!=l&&!b->backsector&&b->v2==l->v1&&fabs((double)b->dx*l->dy-(double)b->dy*l->dx)>1)neighbor=1;}if(!neighbor)continue;
            fixed_t px=l->v1->x+(fixed_t)((tx*48+ty*72)*FRACUNIT),py=l->v1->y+(fixed_t)((ty*48-tx*72)*FRACUNIT);
            if(R_PointInSubsector(px,py)->sector!=room||!P_CheckPosition(player,px,py))continue;
            P_GlobalDigReset();P_UnsetThingPosition(player);player->x=px;player->y=py;player->z=room->floorheight;player->momx=player->momy=player->momz=0;P_SetThingPosition(player);player->floorz=room->floorheight;player->ceilingz=room->ceilingheight;
            player->angle=R_PointToAngle2(px,py,l->v1->x+(fixed_t)(tx*4*FRACUNIT),l->v1->y+(fixed_t)(ty*4*FRACUNIT));
            for(int n=0;n<8;++n)global_hit(i,0,4,room->floorheight/(double)FRACUNIT+40);
            players[0].viewheight=41*FRACUNIT;players[0].viewz=player->z+players[0].viewheight;players[0].deltaviewheight=0;
            I_Render3DLook(700);found=1;
        }
        if(!found)I_Error("No visible corner capture location");phase=5;return;
    }
    if(phase==5){I_Render3DScreenshotTo("corner-crater.png");phase=6;return;}
    if(phase==6&&getenv("DOOM_TEST_FLAT_STRESS")){
        int shots=0;uint64_t began=SDL_GetTicksNS();
        // Spread impacts over the map, then measure steady frames separately.
        for(int i=0;i<numlines&&shots<120;++i){line_t *l=&lines[i];if(!l->frontsector)continue;
            float len=hypotf(l->dx/(float)FRACUNIT,l->dy/(float)FRACUNIT);if(len<96)continue;
            fixed_t px=(l->v1->x+l->v2->x)/2+(fixed_t)(l->dy/(float)FRACUNIT/len*40*FRACUNIT);
            fixed_t py=(l->v1->y+l->v2->y)/2-(fixed_t)(l->dx/(float)FRACUNIT/len*40*FRACUNIT);
            subsector_t *sub=R_PointInSubsector(px,py);if(sub->sector!=l->frontsector)continue;
            mobj_t rocket=*player;rocket.type=MT_ROCKET;rocket.x=px;rocket.y=py;rocket.subsector=sub;
            for(int c=0;c<2;++c){P_GlobalDigFlatImpact(&rocket,c);P_GlobalDigImpact(&rocket);}++shots;
        }
        printf("Flat stress: %d floor/ceiling pairs, impact CPU %.3f ms\n",shots,(SDL_GetTicksNS()-began)/1e6);phase=7;return;
    }
    if(phase>=7){if(++phase<265)return;I_Quit();}
    if(phase==6)I_Quit();
}
static void test_settings(void){
    static int phase,frames,was_fullscreen;static SDL_Window *test_window;
    if(gamestate!=GS_LEVEL||gameaction!=ga_nothing)return;
    if(!test_window){int count=0;SDL_Window **windows=SDL_GetWindows(&count);if(count)test_window=windows[0];SDL_free(windows);if(!test_window)return;was_fullscreen=(SDL_GetWindowFlags(test_window)&SDL_WINDOW_FULLSCREEN)!=0;}
    if(phase==0){
        if(++frames==1)I_Render3DSettingsMenu();
        if(frames==3)I_Render3DScreenshot();
        if(frames==8){I_Render3DSettingsKey(SDL_SCANCODE_RIGHT,0);I_Render3DSettingsKey(SDL_SCANCODE_DOWN,0);I_Render3DSettingsKey(SDL_SCANCODE_RETURN,0);phase=1;}
    }else if(phase==1&&gamemap==2){
        I_Render3DSettingsMenu();I_Render3DSettingsKey(SDL_SCANCODE_TAB,0);
        I_Render3DSettingsKey(SDL_SCANCODE_RETURN,0);I_Render3DSettingsKey(SDL_SCANCODE_ESCAPE,0);SDL_SyncWindow(test_window);phase=2;
    }else if(phase==2){
        if(((SDL_GetWindowFlags(test_window)&SDL_WINDOW_FULLSCREEN)!=0)==was_fullscreen)I_Error("Fullscreen setting did not apply");
        I_Render3DSettingsMenu();I_Render3DSettingsKey(SDL_SCANCODE_RETURN,0);I_Render3DSettingsKey(SDL_SCANCODE_ESCAPE,0);SDL_SyncWindow(test_window);phase=3;
    }else if(phase==3){
        if(((SDL_GetWindowFlags(test_window)&SDL_WINDOW_FULLSCREEN)!=0)!=was_fullscreen)I_Error("Fullscreen setting did not restore");
        puts("F4 map selection and fullscreen on/off passed.");I_Quit();
    }
}
static void test_wheel(void){
    static int frame;
    if(gamestate!=GS_LEVEL||gameaction!=ga_nothing)return;
    player_t *p=&players[0];
    if(++frame==1){
        for(int slot=0;slot<NUMWEAPONS;++slot)p->weaponowned[slot]=true;
        for(int slot=0;slot<NUMWEAPONS;++slot){p->pendingweapon=wp_nochange;float angle=slot*6.283185307f/9-1.570796327f;I_Render3DWheelKey(1);I_Render3DWheelMove(cosf(angle)*180,sinf(angle)*150);I_Render3DWheelKey(0);if(p->pendingweapon!=(slot==p->readyweapon?wp_nochange:slot))I_Error("Wheel wrong slot %d",slot);}
        p->weaponowned[wp_bfg]=false;p->pendingweapon=wp_nochange;
        I_Render3DWheelKey(1);I_Render3DWheelMove(cosf(6*6.283185307f/9-1.570796327f)*180,sinf(6*6.283185307f/9-1.570796327f)*150);I_Render3DWheelKey(0);
        if(p->pendingweapon!=wp_nochange)I_Error("Wheel granted unowned weapon");
        I_Render3DWheelKey(1);I_Render3DWheelKey(-1);if(I_Render3DWheelOpen()||p->pendingweapon!=wp_nochange)I_Error("Wheel cancel failed");
        p->readyweapon=wp_chainsaw;p->cmd.buttons=BT_CHANGE|(wp_fist<<BT_WEAPONSHIFT);P_PlayerThink(p);p->cmd.buttons=0;
        if(p->pendingweapon!=wp_fist)I_Error("Chainsaw prevented fist selection");
        p->pendingweapon=wp_nochange;I_Render3DWheelKey(1);I_Render3DWheelMove(90,-90);
        extern int I_TestWheelInterpolation(void);
        if(!I_TestWheelInterpolation())I_Error("Wheel smooth interpolation failed");
        int before=leveltime;for(int i=0;i<40;++i)P_Ticker();
        if(leveltime-before!=2)I_Error("Wheel slow motion rate failed");
        I_Render3DWheelKey(-1);before=leveltime;P_Ticker();
        if(leveltime-before!=1)I_Error("Wheel normal speed restoration failed");
        I_Render3DWheelKey(1);
    }
    if(frame==3)I_Render3DScreenshot();
    if(frame==8){I_Render3DWheelKey(-1);puts("Weapon wheel: nine slots, unowned rejection, cancel and chainsaw/fist toggle passed.");I_Quit();}
}
#endif
static void test_sigil_route(void){
    extern int M_TestEpisodeChoice(int slot);
    static int started,expected=1,finale_frames;
    int e=test_episode==6?6:5,secret=e==6?3:6;
    if(gameaction!=ga_nothing)return;
    if(!started&&gamestate==GS_LEVEL){
        int slot=e==6&&W_CheckNumForName("E5M1")>=0?5:4;
        if(!M_TestEpisodeChoice(slot))I_Error("Missing SIGIL episode menu entry");
        started=1;
    }else if(gamestate==GS_LEVEL){
        const mapinfo_t *info=G_MapInfo(e,expected);
        if(gameepisode!=e||gamemap!=expected||!info||!info->title[0]||!info->music[0]||!info->sky[0])
            I_Error("Wrong SIGIL map or metadata at E%dM%d",e,expected);
        if(expected==1&&strcmp(info->episodepic,e==6?"M_EPI6":"M_EPI5"))I_Error("Wrong episode picture");
        printf("Loaded E%dM%d %s %s %s\n",e,expected,info->title,info->sky,info->music);
        if(expected==secret)G_SecretExitLevel();else G_ExitLevel();
    }else if(gamestate==GS_INTERMISSION){
        expected=expected==secret?9:expected==9?secret+1:expected+1;
        if(wminfo.next!=expected-1)I_Error("Wrong SIGIL exit to E%dM%d",e,wminfo.next+1);
        G_WorldDone();
    }else if(gamestate==GS_FINALE&&++finale_frames>10){
        const mapinfo_t *info=G_MapInfo(e,8);
        if(expected!=8||!info||strcmp(info->endpic,"CREDIT")||!strstr(info->intertext,e==6?"Satan":"Baphomet"))I_Error("SIGIL ending missing");
        puts("SIGIL episode, intermission, secret route and ending passed.");I_Quit();
    }
}
static int player_attacks;
static void (*renderer_attack)(player_t *);
static void observe_attack(player_t *player) {
    ++player_attacks;
    if(renderer_attack)renderer_attack(player);
}
static void (*renderer_flash)(mobj_t *,int,int);
static void observe_flash(mobj_t *source,int weapon,int projectile)
{
    if(source->player) ++player_flashes; else ++enemy_flashes;
#ifdef DOOM_RENDER3D
    if(getenv("DOOM_CAPTURE_FLASH_TEST") &&
       ((source->player && player_flashes==1)||(!source->player && enemy_flashes==1))) I_Render3DScreenshot();
#endif
    if(renderer_flash) renderer_flash(source,weapon,projectile);
}
#ifdef DOOM_RENDER3D
static unsigned serial_before_change;
static int projectile_capture;
#endif
static void key(evtype_t type, int value)
{
    event_t event = {type, value, 0, 0};
    D_PostEvent(&event);
}
static int crumbleEvents;
static void countCrumble(float x,float y,float z){++crumbleEvents;}
static int timeTestWheel(void) {return 1;}
static int rewindThingAlive(mobj_t *actor) {
    for(thinker_t *t=thinkercap.next;t!=&thinkercap;t=t->next)
        if(t==&actor->thinker&&t->function.acp1==(actionf_p1)P_MobjThinker)return 1;
    return 0;
}
static void test_rewind(void) {
    static int stage;static unsigned serial;
    if(gamestate!=GS_LEVEL||gameaction!=ga_nothing||!players[0].mo)return;
    if(stage){
        if(r_levelserial==serial)return;
        if(P_RewindSeconds()!=0||P_RewindActive()||Z_RewindRetiredBytes())I_Error("Rewind history survived map reload");
        puts("PASS full-state rewind: actor resurrection and links, pickups, ammo, death, doors, RNG, branching, history bound, allocator and level reset");I_Quit();return;
    }
    if(R_RewindReady&&!R_RewindReady())return;
    P_RewindClear();p_rewind=1;P_BulletTimeReset();
    player_t *p=&players[0];p->cmd=(ticcmd_t){0};p->health=p->mo->health=100;
    p->ammo[am_clip]=20;p->weaponowned[wp_shotgun]=true;
    mobj_t *enemy=P_SpawnMobj(p->mo->x+96*FRACUNIT,p->mo->y,ONFLOORZ,MT_TROOP);
    enemy->target=p->mo;
    mobj_t *clip=P_SpawnMobj(p->mo->x,p->mo->y,ONFLOORZ,MT_CLIP);
    mobj_t *rocket=P_SpawnMobj(p->mo->x,p->mo->y,p->mo->z+32*FRACUNIT,MT_ROCKET);
    rocket->target=p->mo;rocket->tracer=enemy;
    int sector=numsectors-1;
    vldoor_t *door=Z_Malloc(sizeof(*door),PU_LEVSPEC,NULL);memset(door,0,sizeof(*door));
    door->thinker.function.acp1=(actionf_p1)T_VerticalDoor;door->sector=&sectors[sector];
    door->type=normal;door->direction=1;door->speed=FRACUNIT;
    door->topheight=sectors[sector].ceilingheight+128*FRACUNIT;door->topwait=150;
    sectors[sector].specialdata=door;P_AddThinker(&door->thinker);
    if(getenv("DOOM_TEST_QUAKE_EFFECT_REWIND")){extern void I_TestQuakeBlastRewind(int);I_TestQuakeBlastRewind(0);}
    P_RewindCapture();
    int digSize=P_GlobalDigSaveSize(),solidSize=SV_SaveSize();
    unsigned char *oldDig=malloc(digSize),*oldSolid=solidSize?malloc(solidSize):NULL;
    P_GlobalDigSave(oldDig);if(solidSize)SV_Save(oldSolid);
    player_t baseline=*p;mobj_t oldEnemy=*enemy,oldClip=*clip,oldRocket=*rocket;
    fixed_t oldCeiling=sectors[sector].ceilingheight;int oldtime=leveltime;
    extern int prndindex;int oldrandom=prndindex;
    extern fixed_t attackrange;fixed_t oldAttackRange=attackrange;attackrange=MELEERANGE;
    P_TouchSpecialThing(clip,p->mo);P_DamageMobj(enemy,p->mo,p->mo,10000);P_RemoveMobj(rocket);
    if(P_GlobalDigEnabled()||SV_MapMode()) {
        int changed=0;
        for(int i=0;i<numlines&&!changed;++i){
            line_t *l=&lines[i];if(l->backsector||!l->frontsector||l->sidenum[0]<0)continue;
            fixed_t x=(fixed_t)(((int64_t)l->v1->x+l->v2->x)/2),y=(fixed_t)(((int64_t)l->v1->y+l->v2->y)/2);
            fixed_t z=l->frontsector->floorheight+32*FRACUNIT;
            if(SV_MapMode()){
                float dx=l->dx/(float)FRACUNIT,dy=l->dy/(float)FRACUNIT,length=hypotf(dx,dy);if(length<1)continue;
                float point[6]={x/(float)FRACUNIT,y/(float)FRACUNIT,z/(float)FRACUNIT,dy/length,-dx/length,0};
                SV_Impact(point,-1,8);changed=SV_SaveSize()>solidSize;
            }else {P_GlobalDigBulletWall(p->mo,i,0,x,y,z);changed=P_GlobalDigSaveSize()>digSize;}
        }
        if(!changed)I_Error("Rewind destruction fixture could not chip a wall");
    }
    for(int i=0;i<12;++i){p->cmd=(ticcmd_t){0};P_Ticker();P_RewindCapture();}
    if(rewindThingAlive(clip)||rewindThingAlive(rocket)||enemy->health>0||p->ammo[am_clip]==baseline.ammo[am_clip])I_Error("Rewind fixture did not change world");
    if(sectors[sector].ceilingheight==oldCeiling)I_Error("Rewind fixture door did not move");
    P_RewindKey(1);
    for(int i=0;i<12;++i)if(!P_RewindTicker())I_Error("Rewind did not consume simulation tick");
    if(leveltime!=oldtime||memcmp(p,&baseline,sizeof(*p))||memcmp(enemy,&oldEnemy,sizeof(*enemy))||memcmp(clip,&oldClip,sizeof(*clip))||memcmp(rocket,&oldRocket,sizeof(*rocket)))I_Error("Rewind did not restore exact player/actor state");
    if(!rewindThingAlive(clip)||!rewindThingAlive(rocket)||rocket->tracer!=enemy||enemy->target!=p->mo)I_Error("Rewind lost actor links or resurrected pickup/projectile");
    if(attackrange!=oldAttackRange)I_Error("Rewind lost the puff attack context");
    if(prndindex!=oldrandom||sectors[sector].ceilingheight!=oldCeiling||sectors[sector].specialdata!=door)I_Error("Rewind lost RNG or door state");
    if(getenv("DOOM_TEST_QUAKE_EFFECT_REWIND")){extern void I_TestQuakeBlastRewind(int);I_TestQuakeBlastRewind(1);}
    if(P_GlobalDigSaveSize()!=digSize||SV_SaveSize()!=solidSize)I_Error("Rewind did not undo destruction");
    unsigned char *restoredDig=malloc(digSize),*restoredSolid=solidSize?malloc(solidSize):NULL;
    P_GlobalDigSave(restoredDig);if(solidSize)SV_Save(restoredSolid);
    if(memcmp(restoredDig,oldDig,digSize)||(solidSize&&memcmp(restoredSolid,oldSolid,solidSize)))I_Error("Rewind destruction records differ");
    free(oldDig);free(oldSolid);free(restoredDig);free(restoredSolid);
    for(int i=0;i<4;++i)if(!P_RewindTicker()||leveltime!=oldtime)I_Error("Oldest rewind frame did not hold");
    P_RewindKey(0);if(P_RewindTicker())I_Error("Rewind did not resume on release");
    // Branch, die, then rewind into the living timeline again.
    p->cmd=(ticcmd_t){0};P_Ticker();P_RewindCapture();int aliveTime=leveltime;
    P_DamageMobj(p->mo,NULL,NULL,10000);p->cmd=(ticcmd_t){0};P_Ticker();P_RewindCapture();
    if(p->playerstate!=PST_DEAD)I_Error("Rewind death fixture failed");
    P_RewindKey(1);P_RewindTicker();P_RewindKey(0);P_RewindTicker();
    if(leveltime!=aliveTime||p->health<=0||p->playerstate!=PST_LIVE)I_Error("Rewind did not undo player death");
    // Fresh captures after a branch must not revisit the discarded future.
    double captureMs=0,peakCaptureMs=0;
    for(int i=0;i<750;++i){
        p->cmd=(ticcmd_t){0};p->cheats|=CF_GODMODE;
        if(i%5==0){mobj_t *m=P_SpawnMobj(p->mo->x,p->mo->y,p->mo->z+32*FRACUNIT,MT_PUFF);P_RemoveMobj(m);}
        P_Ticker();Uint64 begin=SDL_GetPerformanceCounter();P_RewindCapture();
        double ms=1000.0*(SDL_GetPerformanceCounter()-begin)/SDL_GetPerformanceFrequency();captureMs+=ms;if(ms>peakCaptureMs)peakCaptureMs=ms;
    }
    if(P_RewindSeconds()>20.01f||P_RewindMemory()>128u*1024u*1024u)I_Error("Rewind exceeded history bounds");
    printf("Rewind history: %.2f seconds, %.2f MiB, capture %.3f ms average / %.3f ms peak\n",P_RewindSeconds(),P_RewindMemory()/1048576.0,captureMs/750,peakCaptureMs);
    P_RewindKey(1);for(int i=0;i<200;++i)P_RewindTicker();P_RewindKey(0);P_RewindTicker();
    Z_CheckHeap();P_RewindClear();Z_CheckHeap();
    if(Z_RewindRetiredBytes())I_Error("Rewind leaked retired zone blocks");
    P_Ticker();P_RewindCapture();serial=r_levelserial;stage=1;G_DeferedInitNew(sk_medium,1,1);
}
static void test_time_controls(void) {
    static int stage;static unsigned serial;
    if(gamestate!=GS_LEVEL||gameaction!=ga_nothing||!players[0].mo)return;
    if(stage) {
        if(r_levelserial==serial)return;
        if(P_BulletTimeActive()||P_WorldTimeScale()!=1)I_Error("Bullet time survived level reload");
        puts("PASS bullet time physics, full-speed turning, input buffering, wheel composition, pause, demos and level reset");I_Quit();return;
    }
    player_t *p=&players[0];P_BulletTimeReset();p->cmd=(ticcmd_t){0};
    p_bullettime=0;P_BulletTimeToggle();
    if(P_BulletTimeActive())I_Error("Disabled bullet-time preference ignored");
    p_bullettime=1;
    int start=leveltime;
    P_BulletTimeToggle();if(!P_BulletTimeActive()||P_WorldTimeScale()!=.30f)I_Error("Bullet time did not enable");
    angle_t angle=p->mo->angle;
    for(int i=0;i<40;++i){p->cmd.angleturn=123;P_Ticker();}
    if(leveltime-start!=12)I_Error("Bullet time was not 30 percent speed");
    if(p->mo->angle-angle!=(angle_t)(40*123*65536))I_Error("Bullet time slowed aiming");
    for(int percent=10;percent<=100;percent+=5){
        P_BulletTimeReset();p_bullettime_speed=(float)percent;P_BulletTimeToggle();start=leveltime;
        for(int i=0;i<100;++i)P_Ticker();
        if(leveltime-start!=percent)I_Error("Configured bullet time speed did not match %d percent",percent);
    }
    p_bullettime_speed=30;
    p->cmd=(ticcmd_t){0};P_BulletTimeReset();P_BulletTimeToggle();
    p->weaponowned[wp_shotgun]=true;p->pendingweapon=wp_nochange;
    p->cmd.buttons=BT_CHANGE|(wp_shotgun<<BT_WEAPONSHIFT);P_Ticker();
    p->cmd.buttons=0;for(int i=0;i<3;++i)P_Ticker();
    if(p->pendingweapon!=wp_shotgun)I_Error("Bullet time lost brief weapon selection");
    int (*oldWheel)(void)=R_WheelSlowMotion;R_WheelSlowMotion=timeTestWheel;
    start=leveltime;for(int i=0;i<40;++i)P_Ticker();
    if(leveltime-start!=2)I_Error("Bullet time/wheel compounded incorrectly");
    R_WheelSlowMotion=oldWheel;
    start=leveltime;paused=true;for(int i=0;i<8;++i)P_Ticker();paused=false;
    if(leveltime!=start)I_Error("Bullet time bypassed pause");
    P_BulletTimeToggle();start=leveltime;P_Ticker();
    if(P_BulletTimeActive()||leveltime!=start+1)I_Error("Normal speed failed to resume");
    extern int arcade_active;arcade_active=1;
    P_BulletTimeToggle();if(P_BulletTimeActive())I_Error("Bullet time enabled in scored Arcade");
    R_WheelSlowMotion=timeTestWheel;start=leveltime;
    for(int i=0;i<40;++i)P_Ticker();
    if(leveltime-start!=2)I_Error("Time controls broke Arcade weapon-wheel timing");
    R_WheelSlowMotion=oldWheel;arcade_active=0;
    demorecording=true;P_BulletTimeToggle();if(P_BulletTimeActive()||P_WorldTimeScale()!=1)I_Error("Bullet time changed demo recording");demorecording=false;
    netgame=true;P_BulletTimeToggle();if(P_BulletTimeActive()||P_WorldTimeScale()!=1)I_Error("Bullet time changed network simulation");netgame=false;
    P_BulletTimeToggle();serial=r_levelserial;stage=1;G_DeferedInitNew(sk_medium,1,1);
}
#ifdef DOOM_RENDER3D
static void test_rewind_live(void) {
    static int start=-1,phase,frames,resume;static mobj_t *enemies[3];
    if(gamestate!=GS_LEVEL||gameaction!=ga_nothing||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;
    player_t *p=&players[0];p->cheats|=CF_GODMODE;
    if(start<0){
        start=gametic;P_RewindClear();p_rewind=1;R_SetViewSize(11,0);
        float angle=p->mo->angle*(6.283185307f/4294967296.f);
        for(int i=0;i<3;++i)enemies[i]=P_SpawnMobj(p->mo->x+(fixed_t)(cosf(angle)*(96+i*24)*FRACUNIT),p->mo->y+(fixed_t)(sinf(angle)*(96+i*24)*FRACUNIT),ONFLOORZ,MT_TROOP);
        p->weaponowned[wp_chaingun]=true;p->readyweapon=wp_chaingun;p->pendingweapon=wp_nochange;p->ammo[am_clip]=200;P_SetupPsprites(p);
    }
    int t=gametic-start;
    if(phase==0){
        for(int i=0;i<3;++i)if(t>=30+i*25&&enemies[i]&&enemies[i]->health>0){P_DamageMobj(enemies[i],p->mo,p->mo,150);enemies[i]=NULL;}
        if(t>=120){I_Render3DScreenshotTo("rewind-future.png");phase=1;}
    }else if(phase==1){
        P_RewindKey(1);for(int i=0;i<4;++i)P_RewindTicker();
        if(++frames==12)I_Render3DScreenshotTo("rewind-active.png");
        if(frames==40){I_Render3DScreenshotTo("rewind-past.png");P_RewindKey(0);P_RewindTicker();resume=gametic;phase=2;}
    }else if(phase==2){
        if(gametic-resume>=60){puts("PASS live rendered rewind and resumed gameplay with Fluid weapons, bodies and GPU caches");I_Quit();}
    }
    if(t>600)I_Error("Live rewind render test timed out");
}
#endif
static void clean_run_step(int n) {
    extern ticcmd_t netcmds[MAXPLAYERS][BACKUPTICS];
    int buf=(gametic/ticdup)%BACKUPTICS;
    netcmds[0][buf]=(ticcmd_t){0};
    if(RunReplay_Recording()) {
        netcmds[0][buf].forwardmove=n<50?20:0;
        netcmds[0][buf].angleturn=n%7==0?400:0;
        netcmds[0][buf].buttons=n>=12&&n%18<9?BT_ATTACK:0;
        if(getenv("DOOM_TEST_SHOTTY_REPLAY")){
            if(n==35)players[0].cheats&=~CF_TUINSHOTTY;
            if(n==85)players[0].cheats|=CF_TUINSHOTTY;
            netcmds[0][buf].buttons=BT_ATTACK;
        }
        tourpitch=.2f*sinf(n*.1f);
        P_BulletTimeSet(n>=60&&n<100);
        if(getenv("DOOM_TEST_FLASHLIGHT_REPLAY")){
            int light=n>=35&&n<55?1:n>=55&&n<90?2:0;
            p_runaux=light==1?RUN_AUX_FLASHLIGHT_TOOL:0;
            if(R_RunReplayView)R_RunReplayView(tourpitch,light);
        }
    }
    G_Ticker();++gametic;
}
static void test_clean_run(void) {
    static int stage;
    if(gamestate!=GS_LEVEL||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;
    if(stage)return;
    stage=1;
    /* Keep this deterministic core regression independent of render cadence. */
#ifdef DOOM_RENDER3D
    if(getenv("DOOM_TEST_PHASE_REPLAY")){extern void I_TestBossPhases(int);I_TestBossPhases(1);}
    if(getenv("DOOM_TEST_RETRO_REPLAY")){extern void I_TestRetroBloodOption(int,int);I_TestRetroBloodOption(1,1);}
    if(getenv("DOOM_TEST_BERSERK_REPLAY")){extern void I_TestTimedBerserkOption(int);I_TestTimedBerserkOption(1);P_GivePower(&players[0],pw_strength);}
#endif
    /* This fixture deliberately records slow motion; the game defaults to off. */
    p_bullettime=1;p_bullettime_speed=30;P_BulletTimeReset();
    R_BeforeTic=NULL;R_RewindReady=NULL;R_RewindState=NULL;R_RewindRestored=NULL;
    players[0].cheats|=CF_GODMODE;
    mobj_t *trail=P_SpawnMobj(players[0].mo->x+96*FRACUNIT,players[0].mo->y,players[0].mo->z+48*FRACUNIT,MT_TRACER);
    trail->target=players[0].mo;trail->momx=FRACUNIT;
    extern fixed_t attackrange;attackrange=MELEERANGE;
    int shotty=getenv("DOOM_TEST_SHOTTY_REPLAY")!=NULL;
    if(shotty){
        player_t *p=&players[0];
        p->cheats|=CF_TUINSHOTTY;
        p->weaponowned[wp_shotgun]=true;
        p->readyweapon=wp_shotgun;
        p->ammo[am_shell]=40;
        P_SetupPsprites(p);
    }
    RunReplay_Record();RunReplay_Service();G_DoLoadGame();
    if(attackrange!=0)I_Error("Recording inherited a previous melee attack");
    for(int i=0;i<150;++i){
        clean_run_step(i);
        if(shotty&&i==34&&players[0].ammo[am_shell]>38)I_Error("Shotgun replay fixture did not rapid fire");
    }
    if(!RunReplay_Recording()||RunReplay_Cursor()!=150)I_Error("Clean recorder did not capture 150 ticks: %s",RunReplay_Status());
    P_RewindKey(1);for(int i=0;i<35;++i)P_RewindTicker();P_RewindKey(0);P_RewindTicker();
    size_t kept=RunReplay_Cursor();
    if(kept>=150||kept<1)I_Error("Clean recorder did not trim rewind branch");
    for(int i=0;i<90;++i)clean_run_step(i+35);
    size_t expected=kept+90;
    if(RunReplay_Cursor()!=expected)I_Error("Clean recorder branch length");
    /* Natural level progression creates another checkpoint, not a second tool. */
    G_ExitLevel();G_Ticker();++gametic;
    if(gamestate!=GS_INTERMISSION)I_Error("Clean run level transition fixture");
    G_WorldDone();G_Ticker();++gametic;
    for(int i=0;i<50;++i)clean_run_step(i+20);
    expected+=RunReplay_Cursor();
    if(!RunReplay_Recording()||gamemap!=2)I_Error("Clean run lost recording at level transition");
    int finalShells=players[0].ammo[am_shell];
    int finalCheats=players[0].cheats;
    uint32_t checksum=RunReplay_Checksum();
    RunReplay_Stop();RunReplay_Service();
    char path[1024];snprintf(path,sizeof path,"%s",RunReplay_LastFile());
    if(!path[0])I_Error("Clean run not saved: %s",RunReplay_Status());
    void *layoutNoise[24];for(int i=0;i<24;++i)layoutNoise[i]=Z_Malloc(73+i*197,PU_STATIC,NULL);
    attackrange=MELEERANGE;int oldBulletPreference=p_bullettime;p_bullettime=0;
    if(getenv("DOOM_TEST_RETRO_REPLAY"))p_barrelcorpsegibs=0;
    if(getenv("DOOM_TEST_BERSERK_REPLAY"))p_timedberserk=0;
    if(getenv("DOOM_TEST_PHASE_REPLAY"))p_bossphase=0;
    RunReplay_PlayFile(path);RunReplay_Service();G_DoLoadGame();
    if(getenv("DOOM_TEST_RETRO_REPLAY")&&!p_barrelcorpsegibs)I_Error("Replay did not restore barrel corpse gib option");
    if(getenv("DOOM_TEST_BERSERK_REPLAY")&&!p_timedberserk)I_Error("Replay did not restore timed Berserk option");
    if(getenv("DOOM_TEST_PHASE_REPLAY")&&!p_bossphase)I_Error("Replay did not restore boss second-phase option");
    if(attackrange!=0)I_Error("Playback inherited the previous melee range");
    int playbackTicks=0,lightModes=0;
    for(int i=0;i<(int)expected+2;++i){
        if(!strstr(RunReplay_Status(),"Replay finished"))++playbackTicks;
        clean_run_step(0);if(getenv("DOOM_TEST_FLASHLIGHT_REPLAY")&&R_RunReplayLight)lightModes|=1<<R_RunReplayLight();if(strstr(RunReplay_Status(),"diverged"))I_Error("%s",RunReplay_Status());
    }
    if(shotty&&(players[0].ammo[am_shell]!=finalShells||players[0].cheats!=finalCheats))
        I_Error("Shotgun replay changed shell count or cheat flags");
    if(getenv("DOOM_TEST_FLASHLIGHT_REPLAY")&&R_RunReplayLight&&lightModes!=7)I_Error("Replay did not restore off, handheld and headlamp modes");
    if(playbackTicks>=(int)expected-10)I_Error("Clean replay retained bullet-time slowdown");
    if(!strstr(RunReplay_Status(),"Replay finished")||RunReplay_Checksum()!=checksum)I_Error("Clean replay did not finish in identical state: %s",RunReplay_Status());
    if(fabsf(RunReplay_Seconds()-expected/35.0f)>.001f)I_Error("Clean replay included erased ticks");
    RunReplay_Stop();RunReplay_Service();
    for(int i=0;i<24;++i)Z_Free(layoutNoise[i]);
    p_bullettime=oldBulletPreference;
    FILE*f=fopen("RunReplays/corrupt.tcr","wb");fwrite("bad replay",1,10,f);fclose(f);
    RunReplay_PlayFile("RunReplays/corrupt.tcr");RunReplay_Service();
    if(RunReplay_Playing()||!strstr(RunReplay_Status(),"error"))I_Error("Damaged replay not rejected");
    remove("RunReplays/corrupt.tcr");
    printf("PASS clean run: %zu kept ticks, rewind branching, firing, turning, pitch, bullet time, multi-level save/load, normal-speed bullet-time playback, allocator perturbation, exact simulation checksums and damaged-file rejection\n",expected);I_Quit();
}
static void test_clean_run_live(void) {
    static int stage;static size_t expected;static uint32_t checksum;static int start;
    if(strstr(RunReplay_Status(),"diverged"))I_Error("Live %s",RunReplay_Status());
    if(stage==0){if(gamestate!=GS_LEVEL||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;players[0].cheats|=CF_GODMODE;RunReplay_Record();stage=1;start=gametic;}
    else if(stage==1&&RunReplay_Recording()){
        key(ev_keydown,'w');key(ev_keydown,KEY_RCTRL);
        if(RunReplay_Cursor()>70)P_BulletTimeSet(1);
        if(RunReplay_Cursor()>130){P_RewindKey(1);for(int i=0;i<20;++i)P_RewindTicker();P_RewindKey(0);P_RewindTicker();key(ev_keyup,'w');key(ev_keydown,KEY_LEFTARROW);stage=2;}
    }else if(stage==2&&RunReplay_Cursor()>200){
        key(ev_keyup,KEY_RCTRL);key(ev_keyup,KEY_LEFTARROW);expected=RunReplay_Cursor();checksum=RunReplay_Checksum();RunReplay_Stop();RunReplay_Service();RunReplay_PlayLatest();stage=3;
    }else if(stage==3&&strstr(RunReplay_Status(),"Replay finished")){
        if(RunReplay_Checksum()!=checksum||fabsf(RunReplay_Seconds()-expected/35.0f)>.001f)I_Error("Live clean run final state mismatch");
        puts("PASS live rendered clean replay with real input, rewind branch, bullet time, Fluid presentation and exact simulation checksums");I_Quit();
    }
    if(gametic-start>1500)I_Error("Live clean replay timeout: %s",RunReplay_Status());
}
static void test_recorded_map_case(void){
    static int stage;static unsigned serial;
    if(gamestate!=GS_LEVEL||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;
    if(!stage){G_LoadGame("case-seed.dsg");serial=r_levelserial;stage=1;return;}
    if(stage!=1||r_levelserial==serial)return;
    stage=2;R_BeforeTic=NULL;R_RewindReady=NULL;R_RewindState=NULL;R_RewindRestored=NULL;
    RunReplay_Record();RunReplay_Service();G_DoLoadGame();
    FILE *f=fopen("case-inputs.bin","rb");if(!f)I_Error("Missing map-case inputs");
    unsigned char input[104];int count=0;
    extern ticcmd_t netcmds[MAXPLAYERS][BACKUPTICS];
    while(count<1400&&fread(input,1,sizeof input,f)==sizeof input){
        int buf=(gametic/ticdup)%BACKUPTICS;memcpy(&netcmds[0][buf],input,sizeof(ticcmd_t));
        memcpy(&tourpitch,input+8,sizeof(float));int bullet;memcpy(&bullet,input+28,4);P_BulletTimeSet(bullet);
        G_Ticker();++gametic;++count;
    }
    fclose(f);uint32_t expected=RunReplay_Checksum();RunReplay_Stop();RunReplay_Service();
    char path[1024];snprintf(path,sizeof path,"%s",RunReplay_LastFile());
    void *noise[32];for(int i=0;i<32;++i)noise[i]=Z_Malloc(127+i*317,PU_STATIC,NULL);
    RunReplay_PlayFile(path);RunReplay_Service();G_DoLoadGame();int ticks=0;
    while(!strstr(RunReplay_Status(),"finished")&&ticks++<count+2){
        clean_run_step(0);if(strstr(RunReplay_Status(),"diverged"))I_Error("Map case %s",RunReplay_Status());
    }
    if(RunReplay_Checksum()!=expected||!strstr(RunReplay_Status(),"finished"))I_Error("Map case end state mismatch");
    RunReplay_Stop();RunReplay_Service();for(int i=0;i<32;++i)Z_Free(noise[i]);
    printf("PASS recorded custom map case: %d input ticks, allocator perturbation, matching final simulation\n",count);I_Quit();
}
/* Use a supplied saved .tcr and its WADs, then reproduce a prior melee
   attack in the same process. The regression originally stopped at tick 674. */
static void test_existing_run(void){
    static int stage;
    if(stage||gamestate!=GS_LEVEL||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;
    stage=1;R_BeforeTic=NULL;R_RewindReady=NULL;R_RewindState=NULL;R_RewindRestored=NULL;
    extern fixed_t attackrange;
    for(int pass=0;pass<2;++pass){
        attackrange=MELEERANGE;
        RunReplay_PlayFile("case-original.tcr");RunReplay_Service();G_DoLoadGame();
        if(attackrange!=0)I_Error("Replay inherited the previous attack range");
        int ticks=0;
        do {
            clean_run_step(0);++ticks;
            if(strstr(RunReplay_Status(),"diverged")||strstr(RunReplay_Status(),"error"))I_Error("Existing recording: %s",RunReplay_Status());
        }while(RunReplay_Seconds()<40.0f&&ticks<1500);
        if(ticks<200)I_Error("Saved replay regression did not advance gameplay");
        if(RunReplay_Seconds()<40.0f)I_Error("Saved replay did not pass the former stop");
        RunReplay_Stop();RunReplay_Service();
    }
    puts("PASS existing recording: two same-process playbacks past tick 674, with stale melee attack range and strict simulation checksums");I_Quit();
}
#ifdef DOOM_RENDER3D
static void test_retro_blood(void){
    static int stage;
    extern void I_TestRetroBloodOption(int,int);
    extern void I_TestRetroBloodParticles(mobj_t *);
    if(gamestate!=GS_LEVEL||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;
    player_t *p=&players[0];
    if(stage==0){
        p->cmd=(ticcmd_t){0};p->cheats|=CF_GODMODE;
        mobj_t *corpse=P_SpawnMobj(p->mo->x,p->mo->y,ONFLOORZ,MT_POSSESSED);
        mobj_t *barrel=P_SpawnMobj(p->mo->x+24*FRACUNIT,p->mo->y,ONFLOORZ,MT_BARREL);
        corpse->flags|=MF_CORPSE;corpse->flags&=~(MF_SHOOTABLE|MF_SOLID);corpse->health=-1;
        P_SetMobjState(corpse,S_POSS_DIE5);
        I_TestRetroBloodOption(0,0);P_ExplosionGibCorpse(corpse,barrel,128);
        if(corpse->state!=&states[S_POSS_DIE5])I_Error("Corpse gibbing changed when disabled");
        I_TestRetroBloodOption(1,0);I_TestRetroBloodParticles(corpse);
        extern int I_TestRetroSplashCount(void);
        mobj_t *testBody=P_SpawnMobj(p->mo->x,p->mo->y+48*FRACUNIT,ONFLOORZ,MT_MISC63);
        int before=I_TestRetroSplashCount();
        P_LineAttack(p->mo,ANG90,56*FRACUNIT,-(32*FRACUNIT)/48,8);
        if(I_TestRetroSplashCount()<=before||testBody->state!=&states[S_POSS_DIE5])I_Error("Retro corpse shot failed");
        P_RemoveMobj(testBody);
        before=I_TestRetroSplashCount();
        P_RadiusAttack(barrel,p->mo,128);
        if(I_TestRetroSplashCount()<=before||corpse->state!=&states[S_POSS_DIE5])I_Error("Barrel splash without gibbing failed");
        I_TestRetroBloodOption(1,1);
        P_ExplosionGibCorpse(corpse,barrel,24);
        if(corpse->state!=&states[S_POSS_DIE5])I_Error("Corpse gib threshold below 25");
        p_rewind=1;P_RewindClear();P_RewindCapture();
        int kills=p->killcount;P_RadiusAttack(barrel,p->mo,128);
        if(corpse->state!=&states[S_POSS_XDIE9]||corpse->reactiontime>=0||p->killcount!=kills)I_Error("Barrel blast failed to gib corpse or changed kills");
        P_ExplosionGibCorpse(corpse,barrel,128);
        if(corpse->state!=&states[S_POSS_XDIE9])I_Error("Corpse gibbed twice inside one second");
        P_Ticker();P_RewindCapture();
        P_RewindKey(1);P_RewindTicker();P_RewindKey(0);P_RewindTicker();
        if(corpse->state!=&states[S_POSS_DIE5]||corpse->reactiontime<0)I_Error("Rewind lost the pre-gib corpse");
        P_RewindClear();P_ExplosionGibCorpse(corpse,barrel,128);
        int oldtime=leveltime;leveltime+=TICRATE;P_ExplosionGibCorpse(corpse,barrel,128);leveltime=oldtime;
        if(corpse->state!=&states[S_GIBS])I_Error("Retro second-stage gib pile");
        P_RemoveMobj(corpse);
        corpse=P_SpawnMobj(barrel->x-24*FRACUNIT,barrel->y,ONFLOORZ,MT_MISC63);
        P_RadiusAttack(barrel,p->mo,128);
        if(corpse->state!=&states[S_POSS_XDIE9])I_Error("Preplaced Doom Retro corpse did not gib");
        P_RemoveMobj(corpse);
        corpse=P_SpawnMobj(barrel->x-512*FRACUNIT,barrel->y,ONFLOORZ,MT_MISC63);
        P_RadiusAttack(barrel,p->mo,128);
        if(corpse->state!=&states[S_POSS_DIE5])I_Error("Out-of-range corpse gibbed");
        P_RemoveMobj(corpse);P_RemoveMobj(barrel);
        /* Exercise a real barrel's death animation and A_Explode callback,
           including the dead marine decoration (map thing 15). */
        barrel=P_SpawnMobj(p->mo->x+24*FRACUNIT,p->mo->y,ONFLOORZ,MT_BARREL);
        mobj_t *marine=P_SpawnMobj(p->mo->x,p->mo->y,ONFLOORZ,MT_MISC62);
        corpse=P_SpawnMobj(p->mo->x,p->mo->y+24*FRACUNIT,ONFLOORZ,MT_MISC63);
        kills=p->killcount;
        P_DamageMobj(barrel,p->mo,p->mo,10000);
        for(int tick=0;tick<25&&marine->state!=&states[S_PLAY_XDIE9];++tick)P_Ticker();
        if(marine->state!=&states[S_PLAY_XDIE9]||corpse->state!=&states[S_POSS_XDIE9])I_Error("Real barrel explosion missed dead marine or preplaced zombie");
        if(p->killcount!=kills)I_Error("Decorative corpse gibbing awarded extra kills");
        P_RemoveMobj(marine);P_RemoveMobj(corpse);P_RemoveMobj(barrel);
        /* Legacy clean runs stored 1 for barrel-only; new sessions use 3.
           Replaying an older run must not gain rocket corpse damage. */
        mobj_t *rocket=P_SpawnMobj(p->mo->x+24*FRACUNIT,p->mo->y,p->mo->floorz+8*FRACUNIT,MT_ROCKET);
        rocket->target=p->mo;
        marine=P_SpawnMobj(p->mo->x,p->mo->y,ONFLOORZ,MT_MISC62);
        corpse=P_SpawnMobj(p->mo->x,p->mo->y+56*FRACUNIT,ONFLOORZ,MT_MISC63);
        p_barrelcorpsegibs=1;
        P_RadiusAttack(rocket,p->mo,128);
        if(marine->state!=&states[S_PLAY_DIE7]||corpse->state!=&states[S_POSS_DIE5])I_Error("Legacy barrel-only run gained rocket gibs");
        p_barrelcorpsegibs=0;P_RadiusAttack(rocket,p->mo,128);
        if(marine->state!=&states[S_PLAY_DIE7])I_Error("Disabled rocket corpse gibbing changed decorations");
        I_TestRetroBloodOption(1,1);kills=p->killcount;
        P_ExplodeMissile(rocket);
        if(marine->state!=&states[S_PLAY_XDIE9]||corpse->state!=&states[S_POSS_XDIE9]||p->killcount!=kills)I_Error("Real rocket explosion missed corpses or awarded kills");
        extern void I_TestRocketGibTrail(mobj_t *);
        for(int step=0;step<3;++step)P_XYMovement(corpse);
        I_TestRocketGibTrail(corpse);
        P_RemoveMobj(marine);P_RemoveMobj(corpse);P_RemoveMobj(rocket);
        netgame=true;if(P_ExplosionCorpseGibsEnabled())I_Error("Corpse gibs enabled in netgame");netgame=false;
        demoplayback=true;if(P_ExplosionCorpseGibsEnabled())I_Error("Corpse gibs changed classic demos");demoplayback=false;
        stage=1;
        puts("PASS Doom Retro blood: original masks, hit counts, momentum, states, triple floor splats, gib bursts, barrel corpse threshold, two-stage gibs, actual barrel and rocket explosions with dead marine and zombie decorations, no extra kills, private RNG and mode guards");
        I_Render3DScreenshotTo("doomretro-blood.png");return;
    }
    if(stage==1)I_Quit();
}
static void test_timed_berserk(void){
    static int stage;
    if(gamestate!=GS_LEVEL||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;
    player_t *p=&players[0];
    extern void I_TestTimedBerserkOption(int);
    extern void A_Punch(player_t*,pspdef_t*);
    if(stage==0){
        p->cmd=(ticcmd_t){0};p->readyweapon=wp_fist;p->pendingweapon=wp_nochange;
        I_TestTimedBerserkOption(0);P_GivePower(p,pw_strength);
        if(p->powers[pw_strength]!=1)I_Error("Classic Berserk changed while option off");
        P_SetPsprite(p,ps_weapon,S_PUNCH1);if(p->psprites[ps_weapon].tics!=4)I_Error("Classic fist speed changed");
        I_TestTimedBerserkOption(1);p->health=p->mo->health=40;p->readyweapon=wp_pistol;
        mobj_t *pack=P_SpawnMobj(p->mo->x,p->mo->y,p->mo->z,MT_MISC13);P_TouchSpecialThing(pack,p->mo);
        if(p->powers[pw_strength]!=-TIMED_BERSERK_TICS||p->health!=100||p->pendingweapon!=wp_fist||!P_TimedBerserkActive(p))I_Error("Timed Berserk pickup did not heal/start/select fists");
        p->readyweapon=wp_fist;p->pendingweapon=wp_nochange;
        mobj_t *target=NULL;
        for(int i=0;i<8&&!target;++i){
            double a=i*3.141592653589793/4;
            mobj_t *candidate=P_SpawnMobj(p->mo->x+(fixed_t)(cos(a)*48*FRACUNIT),p->mo->y+(fixed_t)(sin(a)*48*FRACUNIT),p->mo->z,MT_CYBORG);
            p->mo->angle=(angle_t)((uint64_t)i*ANG45);
            P_AimLineAttack(p->mo,p->mo->angle,MELEERANGE);
            if(linetarget==candidate)target=candidate;else P_RemoveMobj(candidate);
        }
        if(!target)I_Error("Cannot place Berserk melee fixture");
        int health=target->health;A_Punch(p,&p->psprites[ps_weapon]);
        if(target->health!=health-500)I_Error("Timed Berserk fist did not deal exactly 500");
        P_RemoveMobj(target);
        int total=0;
        for(int phase=0;phase<3;++phase)for(int state=S_PUNCH1;state<=S_PUNCH4;++state){p->refire=phase;P_SetPsprite(p,ps_weapon,state);total+=p->psprites[ps_weapon].tics;}
        if(total!=34)I_Error("Berserk attack cadence was not 50 percent faster");
        p->refire=0;P_SetPsprite(p,ps_weapon,S_PUNCH);P_GivePower(p,pw_strength);P_BulletTimeReset();
        for(int i=0;i<TIMED_BERSERK_TICS-1;++i)P_Ticker();
        if(p->powers[pw_strength]!=-1||!P_TimedBerserkActive(p))I_Error("Berserk timer expired early");
        P_Ticker();if(p->powers[pw_strength]||P_TimedBerserkActive(p))I_Error("Berserk timer did not expire after 30 seconds");
        P_GivePower(p,pw_strength);for(int i=0;i<25;++i)P_Ticker();P_GivePower(p,pw_strength);
        if(p->powers[pw_strength]!=-TIMED_BERSERK_TICS)I_Error("Berserk pickup did not refresh timer");
        netgame=true;if(P_TimedBerserkActive(p))I_Error("Timed Berserk enabled in multiplayer");netgame=false;
        demoplayback=true;if(P_TimedBerserkActive(p))I_Error("Timed Berserk changed demos");demoplayback=false;
        for(int i=0;i<100;++i)P_Ticker();int saved=p->powers[pw_strength];
        G_SaveGame(4,"Timed Berserk test");{extern void G_DoSaveGame(void);extern boolean sendsave;sendsave=false;G_DoSaveGame();}
        p->powers[pw_strength]=0;G_LoadGame("doomsav4.dsg");G_DoLoadGame();
        if(players[0].powers[pw_strength]!=saved)I_Error("Save/load lost Berserk timer");
        remove("doomsav4.dsg");stage=1;return;
    }
    if(stage==1){
        P_GivePower(p,pw_strength);p_rewind=1;P_RewindClear();P_RewindCapture();
        for(int i=0;i<12;++i){p->cmd=(ticcmd_t){0};P_Ticker();P_RewindCapture();}
        int before=players[0].powers[pw_strength];
        P_RewindKey(1);for(int i=0;i<3;++i)P_RewindTicker();P_RewindKey(0);P_RewindTicker();
        if(players[0].powers[pw_strength]>=before)I_Error("Rewind failed to restore Berserk time");
        I_TestTimedBerserkOption(0);P_Ticker();
        if(players[0].powers[pw_strength]<=0||P_TimedBerserkActive(&players[0]))I_Error("Turning off timed mode did not restore classic Berserk");
        I_TestTimedBerserkOption(1);P_GivePower(&players[0],pw_strength);stage=2;
        puts("PASS timed Berserk: classic off, pickup/heal, refresh, exact 500 damage, 50 percent faster fists, 30-second expiration, save/load, rewind and demo/network guards");
        I_Render3DScreenshotTo("timed-berserk.png");return;
    }
    if(stage==2)I_Quit();
}
#endif
#ifdef DOOM_RENDER3D
static mobj_t *boss_pickup(int sprite,int dropped){
    mobj_t *player=players[0].mo;
    for(int type=0;type<NUMMOBJTYPES;++type)if((mobjinfo[type].flags&MF_SPECIAL)&&states[mobjinfo[type].spawnstate].sprite==sprite){
        mobj_t *item=P_SpawnMobj(player->x+4096*FRACUNIT,player->y,player->z,type);
        if(dropped)item->flags|=MF_DROPPED;return item;
    }
    I_Error("Missing boss ammo pickup fixture %d",sprite);return NULL;
}
#endif
#ifdef DOOM_RENDER3D
static int phase_shots(mobj_t *owner,int type){int count=0;
 for(thinker_t *t=thinkercap.next;t!=&thinkercap;t=t->next)if(t->function.acp1==(actionf_p1)P_MobjThinker){mobj_t *m=(mobj_t*)t;if(m->type==type&&m->target==owner)++count;}return count;}
static void test_boss_phase(void){
 extern void I_TestBossPhases(int),I_TestBossOptions(int,int),A_BruisAttack(mobj_t*),A_SPosAttack(mobj_t*),A_BFGSpray(mobj_t*);
 static int stage=0,type=0;static mobj_t *boss;
 if(gamestate!=GS_LEVEL||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;
 player_t *p=&players[0];
 if(!stage){
  if(p_bossphase)I_Error("Boss phases not off by default");
  I_TestBossOptions(0,1);I_TestBossPhases(1);p->cheats|=CF_GODMODE;
  type=gameepisode==1?MT_BRUISER:gameepisode==2?MT_CYBORG:MT_SPIDER;
  boss=P_SpawnMobj(p->mo->x+(type==MT_BRUISER?256:0)*FRACUNIT,p->mo->y,p->mo->z,type);boss->target=p->mo;
  mobj_t *brother=NULL;if(type==MT_BRUISER){brother=P_SpawnMobj(boss->x+128*FRACUNIT,boss->y,boss->z,type);brother->target=p->mo;}
  if(!P_BossOwnsAttacks(boss))I_Error("Adaptive attacks not excluded before boss transition");
  if(P_BossSecondPhase(boss))I_Error("Boss phase appeared before player first hit");
  P_DamageMobj(boss,p->mo,p->mo,1);int top=mobjinfo[type].spawnhealth;
  boss->health=top/2+1;if(P_BossSecondPhase(boss)||P_BossEnraged(boss))I_Error("Boss phase above half HP");
  boss->health=top/2;if(!P_BossSecondPhase(boss))I_Error("Boss phase did not start at half HP");
  if(type==MT_CYBORG){
   if(!P_BossEnraged(boss)||P_BossStateTics(boss,S_CYBER_RUN1,3)!=2||P_BossStateTics(boss,S_CYBER_ATK2,12)!=8||P_BossStateTics(boss,S_CYBER_DIE1,10)!=10)I_Error("Cyber half-HP speed/state guards");
   p_bossphase=0;if(P_BossEnraged(boss)||P_BossStateTics(boss,S_CYBER_RUN1,3)!=3)I_Error("Cyber speed toggle ignored");p_bossphase=1;
  }else if(P_BossEnraged(boss))I_Error("Boss accelerated before its return phase");
  int map=gamemap;gamemap=7;if(P_BossSecondPhase(boss))I_Error("Boss phase leaked into another map");gamemap=map;
  p_bossphase=0;if(P_BossSecondPhase(boss))I_Error("Boss phase off ignored");p_bossphase=1;
  netgame=true;if(P_BossSecondPhase(boss))I_Error("Boss phase changed netgame");netgame=false;
  demoplayback=true;if(P_BossSecondPhase(boss))I_Error("Boss phase changed demo");demoplayback=false;
  {extern int arcade_active;arcade_active=1;if(P_BossSecondPhase(boss))I_Error("Boss phase changed Arcade");arcade_active=0;}
  if(type==MT_BRUISER){
   int before=phase_shots(boss,MT_BRUISERSHOT);A_BruisAttack(boss);
   if(phase_shots(boss,MT_BRUISERSHOT)-before!=3)I_Error("Half-HP Baron did not fire triple balls");
   if(P_BossSecondPhase(brother))I_Error("Healthy Baron inherited brother's phase");
   before=phase_shots(brother,MT_BRUISERSHOT);A_BruisAttack(brother);
   if(phase_shots(brother,MT_BRUISERSHOT)-before!=1)I_Error("Healthy brother attack changed");
   puts("PASS boss second phase: independent half-HP Baron thresholds, native triple balls, map/off/mode guards");I_Render3DScreenshotTo("boss-phase.png");stage=3;return;
  }
  if(type==MT_SPIDER){int n=phase_shots(boss,MT_PLASMA);A_SPosAttack(boss);if(phase_shots(boss,MT_PLASMA)-n!=3)I_Error("Spider did not switch to spread plasma");}
  int wait=0;while(!P_BossPhaseWarning()&&wait++<200)P_BossPhaseTick();
  if(!P_BossPhaseWarning()||!P_BossPhaseBusy(boss))I_Error("Boss did not warn before special attack");
  if(strcmp(P_BossPhaseWarning(),type==MT_CYBORG?"ROCKET BARRAGE":"BFG CHARGING"))I_Error("Wrong boss warning");
  unsigned char saved[120],restored[120];if(P_BossHealthSave(saved)!=120)I_Error("Boss phase save layout");
  for(int n=0;n<10;++n)P_BossPhaseTick();
  if(P_BossHealthLoad(saved,120)!=120)I_Error("Boss phase save rejected");P_BossHealthSave(restored);
  if(memcmp(saved,restored,120))I_Error("Boss phase warning/timers/RNG did not restore");
  p_rewind=1;P_RewindClear();P_RewindCapture();for(int n=0;n<5;++n)P_BossPhaseTick();++leveltime;P_RewindCapture();
  P_RewindKey(1);P_RewindTicker();P_RewindKey(0);P_RewindTicker();P_BossHealthSave(restored);
  if(memcmp(saved,restored,120))I_Error("Boss phase rewind lost warning/timers/RNG");
  G_SaveGame(4,"Boss phase warning");{extern void G_DoSaveGame(void);extern boolean sendsave;sendsave=false;G_DoSaveGame();}
  G_LoadGame("doomsav4.dsg");G_DoLoadGame();stage=1;return;
 }
 if(stage==1){
  boss=NULL;for(thinker_t *t=thinkercap.next;t!=&thinkercap;t=t->next)if(t->function.acp1==(actionf_p1)P_MobjThinker&&((mobj_t*)t)->type==type){boss=(mobj_t*)t;break;}
  if(!boss||!P_BossPhaseWarning()||!P_BossPhaseBusy(boss))I_Error("Loaded boss warning not preserved");
  int before=phase_shots(boss,type==MT_CYBORG?MT_ROCKET:MT_BFG),wait=0;
  while(P_BossPhaseWarning()&&wait++<60){if(type==MT_SPIDER){int n=phase_shots(boss,MT_PLASMA);A_SPosAttack(boss);if(phase_shots(boss,MT_PLASMA)!=n)I_Error("Spider fired plasma during BFG warning");}P_BossPhaseTick();}
  if(wait>=60)I_Error("Boss warning did not finish");
  if(type==MT_CYBORG){
   if(phase_shots(boss,MT_ROCKET)!=before)I_Error("Rocket fired before warning finished");
   for(int n=0;n<5*TICRATE;++n)P_BossPhaseTick();
   if(phase_shots(boss,MT_ROCKET)-before!=54||P_BossPhaseBusy(boss))I_Error("Cyber barrage must fire 18 triple volleys in five seconds");
   int n=phase_shots(boss,MT_ROCKET);for(int i=0;i<5*TICRATE;++i)P_BossPhaseTick();
   if(phase_shots(boss,MT_ROCKET)!=n||P_BossPhaseWarning())I_Error("Cyber barrage lacks recovery gap");
  }else{
   if(phase_shots(boss,MT_BFG)-before!=1)I_Error("Spider did not fire exactly one warned BFG");
   for(thinker_t *t=thinkercap.next;t!=&thinkercap;t=t->next)if(t->function.acp1==(actionf_p1)P_MobjThinker&&((mobj_t*)t)->type==MT_BFG&&((mobj_t*)t)->target==boss){A_BFGSpray((mobj_t*)t);break;}
   int n=phase_shots(boss,MT_BFG);for(int i=0;i<5*TICRATE;++i)P_BossPhaseTick();
   if(phase_shots(boss,MT_BFG)!=n||P_BossPhaseWarning())I_Error("Spider BFG lacks recovery gap");
  }
  remove("doomsav4.dsg");
  puts("PASS boss second phase: half HP, warning before shots, exact barrage/BFG, plasma switch, native save/load, rewind and cooldown");
  I_Render3DScreenshotTo("boss-phase.png");stage=3;return;
 }
 I_Quit();
}
#endif
#ifdef DOOM_RENDER3D
static void test_spider_guardians(void){
 extern void I_TestBossPhases(int),I_TestBossOptions(int,int),A_HeadAttack(mobj_t*);
 static int stage;static fixed_t x,y,z,px,py,pz;static angle_t angle;static int flags;
 if(gamestate!=GS_LEVEL||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;
 if(stage==2){I_Quit();return;}
 player_t *p=&players[0];mobj_t *boss=NULL;
 if(!stage){
  I_TestBossOptions(0,1);I_TestBossPhases(1);p->cheats|=CF_GODMODE;
  char map[9];snprintf(map,sizeof map,"E%dM8",gameepisode);int lump=W_GetNumForName(map)+ML_THINGS;
  const mapthing_t *things=W_CacheLumpNum(lump,PU_CACHE);int found=0;
  for(int n=0;n<W_LumpLength(lump)/(int)sizeof(mapthing_t);++n)if(SHORT(things[n].type)==mobjinfo[MT_SPIDER].doomednum){x=SHORT(things[n].x)*FRACUNIT;y=SHORT(things[n].y)*FRACUNIT;angle=(angle_t)((int64_t)SHORT(things[n].angle)*4294967296LL/360);found=1;break;}
  if(!found)I_Error("Spider guardian fixture missing map boss start");
  sector_t *sector=R_PointInSubsector(x,y)->sector;z=sector->floorheight;
  boss=P_SpawnMobj(x,y,z,MT_SPIDER);boss->angle=angle;boss->target=p->mo;flags=boss->flags;
  int placed=0;
  for(int radius=256;radius<=768&&!placed;radius+=128)for(int n=0;n<16&&!placed;++n){angle_t a=(angle_t)((uint64_t)n*4294967296ULL/16);int fine=a>>ANGLETOFINESHIFT;
   fixed_t tx=x+FixedMul(radius*FRACUNIT,finecosine[fine]),ty=y+FixedMul(radius*FRACUNIT,finesine[fine]);
   sector_t *at=R_PointInSubsector(tx,ty)->sector;fixed_t oldz=p->mo->z;p->mo->z=at->floorheight;
   if(!P_CheckPosition(p->mo,tx,ty)||tmceilingz-tmfloorz<p->mo->height){p->mo->z=oldz;continue;}
   P_UnsetThingPosition(p->mo);p->mo->x=tx;p->mo->y=ty;p->mo->z=tmfloorz;p->mo->floorz=tmfloorz;p->mo->ceilingz=tmceilingz;P_SetThingPosition(p->mo);
   if(P_CheckSight(boss,p->mo))placed=1;
  }
  if(!placed)I_Error("No guardian arena player position");
  px=p->mo->x;py=p->mo->y;pz=p->mo->z;
  P_DamageMobj(boss,p->mo,p->mo,1);boss->health=mobjinfo[MT_SPIDER].spawnhealth/4+1;P_BossPhaseTick();
  if(P_BossHidden(boss))I_Error("Spider vanished above quarter HP");
  boss->health=mobjinfo[MT_SPIDER].spawnhealth/4;flags=boss->flags;angle=boss->angle;P_BossPhaseTick();
  for(int n=0;n<2*TICRATE;++n)P_BossPhaseTick();
  if(!P_BossHidden(boss)||(boss->flags&(MF_SOLID|MF_SHOOTABLE)))I_Error("Quarter-HP Spider not hidden and untouchable");
  int health=boss->health;P_DamageMobj(boss,p->mo,p->mo,100);if(boss->health!=health)I_Error("Hidden Spider still takes damage");
  int count=0;
  for(thinker_t *t=thinkercap.next;t!=&thinkercap;t=t->next)if(t->function.acp1==(actionf_p1)P_MobjThinker&&P_BossSpecialCaco((mobj_t*)t)){
   mobj_t *m=(mobj_t*)t;++count;
   if(m->health!=mobjinfo[MT_HEAD].spawnhealth*4||m->radius!=(fixed_t)((int64_t)mobjinfo[MT_HEAD].radius*13/10)||m->height!=(fixed_t)((int64_t)mobjinfo[MT_HEAD].height*13/10)||fabsf(P_BossActorScale(m)-1.3f)>.001f)I_Error("Guardian health or 30 percent size wrong");
   if(P_FluidMoveSpeed(m)!=mobjinfo[MT_HEAD].speed*FRACUNIT*3||P_FluidFloatSpeed(m)!=FLOATSPEED*3)I_Error("Guardian is not three times faster");
   int before=phase_shots(m,MT_HEADSHOT);m->target=p->mo;A_HeadAttack(m);
   if(phase_shots(m,MT_HEADSHOT)-before!=3)I_Error("Guardian did not fire triple balls");
  }
  if(count!=3)I_Error("Expected exactly three guardians, found %d",count);
  G_SaveGame(4,"Spider guardian intermission");{extern void G_DoSaveGame(void);extern boolean sendsave;sendsave=false;G_DoSaveGame();}
  G_LoadGame("doomsav4.dsg");G_DoLoadGame();stage=1;return;
 }
 for(thinker_t *t=thinkercap.next;t!=&thinkercap;t=t->next)if(t->function.acp1==(actionf_p1)P_MobjThinker&&((mobj_t*)t)->type==MT_SPIDER){boss=(mobj_t*)t;break;}
 if(!boss||!P_BossHidden(boss))I_Error("Save/load did not keep Spider hidden");
 int count=0;for(thinker_t *t=thinkercap.next;t!=&thinkercap;t=t->next)if(t->function.acp1==(actionf_p1)P_MobjThinker&&P_BossSpecialCaco((mobj_t*)t)&&((mobj_t*)t)->health>0)++count;
 if(count!=3)I_Error("Save/load lost guardian identities");
 if(getenv("DOOM_CAPTURE_GUARDIANS")){p->mo->angle=R_PointToAngle2(p->mo->x,p->mo->y,x,y);p->viewz=p->mo->z+p->viewheight;puts("PASS live guardian rendering after native load");I_Render3DScreenshotTo("guardians-live.png");stage=2;return;}

 p_rewind=1;P_RewindClear();P_RewindCapture();
 for(thinker_t *t=thinkercap.next,*next;t!=&thinkercap;t=next){next=t->next;if(t->function.acp1==(actionf_p1)P_MobjThinker&&P_BossSpecialCaco((mobj_t*)t))P_DamageMobj((mobj_t*)t,p->mo,p->mo,10000);}
 ++leveltime;P_RewindCapture();P_RewindKey(1);P_RewindTicker();P_RewindKey(0);P_RewindTicker();
 count=0;for(thinker_t *t=thinkercap.next;t!=&thinkercap;t=t->next)if(t->function.acp1==(actionf_p1)P_MobjThinker&&P_BossSpecialCaco((mobj_t*)t)&&((mobj_t*)t)->health>0)++count;
 if(count!=3||!P_BossHidden(boss))I_Error("Guardian rewind failed");p=&players[0];
 p_bossphase=0;P_BossPhaseTick();if(P_BossHidden(boss))I_Error("Disabling phases did not restore Spider");
 ++leveltime;P_RewindCapture();p_bossphase=1;P_RewindKey(1);P_RewindTicker();P_RewindKey(0);P_RewindTicker();
 count=0;for(thinker_t *t=thinkercap.next;t!=&thinkercap;t=t->next)if(t->function.acp1==(actionf_p1)P_MobjThinker&&P_BossSpecialCaco((mobj_t*)t)&&((mobj_t*)t)->health>0)++count;
 if(count!=3||!P_BossHidden(boss))I_Error("Rewind did not restore cancelled guardian intermission");p=&players[0];

 P_UnsetThingPosition(p->mo);p->mo->x=x;p->mo->y=y;p->mo->z=z;P_SetThingPosition(p->mo);
 for(thinker_t *t=thinkercap.next,*next;t!=&thinkercap;t=next){next=t->next;if(t->function.acp1==(actionf_p1)P_MobjThinker&&P_BossSpecialCaco((mobj_t*)t))P_DamageMobj((mobj_t*)t,p->mo,p->mo,10000);}
 P_BossPhaseTick();if(!P_BossHidden(boss))I_Error("Spider telefragged player on occupied return point");
 P_UnsetThingPosition(p->mo);p->mo->x=px;p->mo->y=py;p->mo->z=pz;P_SetThingPosition(p->mo);P_BossPhaseTick();
 if(P_BossHidden(boss)||boss->x!=x||boss->y!=y||boss->z!=z||boss->angle!=angle||boss->flags!=flags||boss->health!=mobjinfo[MT_SPIDER].spawnhealth/4)I_Error("Spider return: hidden %d xyz %d/%d/%d expected %d/%d/%d angle %u/%u flags %x/%x HP %d",P_BossHidden(boss),boss->x,boss->y,boss->z,x,y,z,boss->angle,angle,boss->flags,flags,boss->health);
 if(!P_BossEnraged(boss)||P_BossStateTics(boss,S_SPID_RUN1,3)!=2||P_BossStateTics(boss,S_SPID_ATK1,20)!=13||P_BossStateTics(boss,S_SPID_DIE1,20)!=20)I_Error("Returned Spider speed/state guards");
 if(P_BossStateTics(boss,S_SPID_ATK2,4)+P_BossStateTics(boss,S_SPID_ATK3,4)+P_BossStateTics(boss,S_SPID_ATK4,1)!=6)I_Error("Spider firing cycle not 50 percent faster");
 unsigned char rageSave[120];P_BossHealthSave(rageSave);P_BossHealthLoad(rageSave,120);if(!P_BossEnraged(boss))I_Error("Save lost returned Spider speed");
 p_bossphase=0;if(P_BossEnraged(boss))I_Error("Spider speed ignored option off");p_bossphase=1;
 P_BossPhaseTick();if(P_BossHidden(boss))I_Error("Spider guardian phase repeated");remove("doomsav4.dsg");
 puts("PASS Spider guardians: quarter threshold, exactly three, 4x HP, 1.3x size, 3x speed, triple balls, hidden protection, native save/load, rewind, safe exact return, once only");
 I_Render3DScreenshotTo("spider-guardians.png");stage=2;
}
#endif
#include "arena_take.inc"
static void expectHighlight(const char *title,int expected){
    int found=0;
    for(int i=0;i<hl_count;i++)if(!strcmp(hl_cards[i].title,title))found++;
    if(found!=expected)I_Error("Expected %d of %s, got %d",expected,title,found);
}

static void testExtraHighlights(void){
    player_t *p=&players[0];
    mobj_t foe={0};
    foe.type=MT_CYBORG;foe.flags=MF_COUNTKILL;foe.health=1;
    foe.x=p->mo->x+1100*FRACUNIT;foe.y=p->mo->y;
    HL_Reset(0);
    HL_Shot(wp_pistol,0);HL_Damage(&foe,p->mo,p->mo,1);HL_End();HL_Build();
    expectHighlight("PEASHOOTER",1);
    expectHighlight("LONG SHOT",1);
    HL_Reset(0);
    int hp=p->health;p->health=1;
    foe.type=MT_TROOP;
    HL_Damage(p->mo,&foe,&foe,5);HL_Damage(&foe,p->mo,p->mo,1);
    p->health=hp;HL_Build();
    expectHighlight("STILL STANDING",1);
    expectHighlight("RETURN TO SENDER",1);
    int weapon=p->readyweapon;
    HL_Reset(0);
    for(int i=0;i<5;i++){
        p->readyweapon=wp_fist;HL_Damage(&foe,p->mo,p->mo,1);
        p->readyweapon=wp_chainsaw;HL_Damage(&foe,p->mo,p->mo,1);
    }
    p->readyweapon=weapon;HL_Build();
    expectHighlight("FIGHT CLUB",1);
    expectHighlight("LUMBERJACK",1);
    HL_Reset(0);
    for(int i=0;i<5;i++){
        p->readyweapon=i;HL_Damage(&foe,p->mo,p->mo,1);
    }
    p->readyweapon=weapon;HL_Build();
    expectHighlight("WALKING ARSENAL",1);
    HL_Reset(0);
    int items=totalitems;
    p->itemcount=totalitems=5;p->secretcount=1;totalsecret=2;
    wminfo.partime=leveltime;HL_Build();
    expectHighlight("CLEAN SWEEP",1);
    expectHighlight("SO CLOSE",1);
    expectHighlight("RIGHT ON TIME",1);
    totalitems=items;p->itemcount=p->secretcount=totalsecret=wminfo.partime=0;
}

static void testQuietHighlights(void){
    player_t *p=&players[0];
    p->cheats|=CF_GODMODE;
    leveltime=100*TICRATE;wminfo.partime=0;
    totalkills=totalsecret=0;
    testExtraHighlights();
    HL_Reset(0);HL_Build();
    expectHighlight("NOTHING TO SEE HERE",1);
    expectHighlight("SIGHTSEEING",0);
    HL_Reset(0);HL_Shot(wp_pistol,0);HL_End();HL_Build();
    expectHighlight("ANOTHER DAY AT THE OFFICE",1);

    fixed_t x=p->mo->x,y=p->mo->y;
    mobj_t *last=P_SpawnMobj(x,y,ONFLOORZ,MT_HEAD);
    mobj_t *other=P_SpawnMobj(x,y,ONFLOORZ,MT_TROOP);
    totalkills=2;wminfo.partime=30*TICRATE;
    HL_Reset(0);HL_Build();
    expectHighlight("YOU CALL THAT HELL?",1);
    expectHighlight("IN A HURRY",1);
    expectHighlight("SIGHTSEEING",1);
    expectHighlight("THE ONE THAT GOT AWAY",0);
    wminfo.partime=0;
    HL_Reset(0);HL_Damage(p->mo,NULL,NULL,5);HL_Build();
    expectHighlight("PACIFIST",1);
    HL_Reset(0);HL_Melee();HL_Build();
    expectHighlight("PACIFIST",0);
    expectHighlight("JUST PASSING THROUGH",1);
    other->health=0;
    HL_Reset(1);HL_Build();
    expectHighlight("THE ONE THAT GOT AWAY",1);
    expectHighlight("YOU CALL THAT HELL?",0);
    if(hl_cards[0].types[0]!=last->type)I_Error("Wrong survivor");
    other->health=60;HL_Build();
    expectHighlight("THE ONE THAT GOT AWAY",0);
    P_RemoveMobj(other);
    HL_Reset(0);HL_Shot(wp_shotgun,0);HL_End();
    G_ExitLevel();
}

void I_TestFrame(void)
{
    if(getenv("TUIN_ARENA_TAKE")){
        static int recording;
        if(recording || gamestate!=GS_LEVEL || !players[0].mo || gametic<12) return;
        recording=1;
        arenaTake(atoi(getenv("TUIN_ARENA_TAKE")));
        return;
    }
    int test_tic=gametic-test_start;
#ifdef DOOM_RENDER3D
    if(getenv("DOOM_TEST_SCROLL_DAMAGE")){
        static int start=-1,phase=0;
        if(gamestate!=GS_LEVEL||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;
        if(start<0){
            start=gametic;float x=players[0].mo->x/(float)FRACUNIT,y=players[0].mo->y/(float)FRACUNIT;
            printf("Saved wall view E%dM%d at %.1f %.1f angle %u\n",gameepisode,gamemap,x,y,players[0].mo->angle);
            for(int i=0;i<numlines;++i){line_t *l=&lines[i];float ax=l->v1->x/(float)FRACUNIT,ay=l->v1->y/(float)FRACUNIT,dx=l->dx/(float)FRACUNIT,dy=l->dy/(float)FRACUNIT;
                float len=dx*dx+dy*dy;if(len<1)continue;float t=fmaxf(0,fminf(1,((x-ax)*dx+(y-ay)*dy)/len));
                if(hypotf(x-ax-t*dx,y-ay-t*dy)>180)continue;
                for(int s=0;s<2;++s)if(l->sidenum[s]>=0){side_t *a=&sides[l->sidenum[s]];char top[9]={0},mid[9]={0},bottom[9]={0};
                    R_TextureName(a->toptexture,top);R_TextureName(a->midtexture,mid);R_TextureName(a->bottomtexture,bottom);
                    printf("Nearby line %d special %d side %d textures %s/%s/%s sector %d offset %.2f %.2f\n",i,l->special,s,top,mid,bottom,(int)(a->sector-sectors),a->textureoffset/(float)FRACUNIT,a->rowoffset/(float)FRACUNIT);}
            }
        }
        if(phase==0&&gametic-start>=6){extern void I_TestScrollingDamage(int);I_TestScrollingDamage(0);phase=1;}
        if(phase==1&&gametic-start>=24){extern void I_TestScrollingDamage(int);I_TestScrollingDamage(1);phase=2;I_Render3DScreenshotTo("scrolling-wall.png");return;}
        if(phase==2)I_Quit();return;
    }
    if(getenv("DOOM_TEST_UV_FAST")){
        extern void G_InitNew(skill_t,int,int),G_DoNewGame(void);
        extern int M_TestUVFastMenu(int);
        if(gamestate!=GS_LEVEL||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;
        if(getenv("DOOM_CAPTURE_SKILL_MENU")){
            static int frames;
            if(++frames==1&&!M_TestUVFastMenu(0))I_Error("Six-skill menu mapping failed");
            if(frames==5)I_Render3DScreenshotTo("ultra-violence-ii-menu.png");if(frames>6)I_Quit();return;
        }
        if(sk_nightmare!=4||sk_ultraviolence2!=5)I_Error("Original skill numbers changed");
        fastparm=respawnparm=nomonsters=false;
        G_InitNew(sk_hard,1,1);
        int uvActors[NUMMOBJTYPES]={0},uvKills=totalkills,uvItems=totalitems;
        for(thinker_t *t=thinkercap.next;t!=&thinkercap;t=t->next)if(t->function.acp1==(actionf_p1)P_MobjThinker)++uvActors[((mobj_t*)t)->type];
        int normalTics=states[S_SARG_RUN1].tics;
        fixed_t normalImp=mobjinfo[MT_TROOPSHOT].speed;
        if(!M_TestUVFastMenu(1))I_Error("UV II menu choice missing");G_DoNewGame();
        if(gameskill!=sk_ultraviolence2||!G_FastMonsters()||respawnmonsters||fastparm)I_Error("UV II did not select fast-only skill");
        int fastActors[NUMMOBJTYPES]={0};for(thinker_t *t=thinkercap.next;t!=&thinkercap;t=t->next)if(t->function.acp1==(actionf_p1)P_MobjThinker)++fastActors[((mobj_t*)t)->type];
        if(totalkills!=uvKills||totalitems!=uvItems||memcmp(uvActors,fastActors,sizeof(uvActors)))I_Error("UV II changed Ultra-Violence map population");
        if(states[S_SARG_RUN1].tics!=(normalTics>>1)||mobjinfo[MT_TROOPSHOT].speed!=20*FRACUNIT)I_Error("Fast state/projectile rules missing");
        player_t *p=&players[0];p->ammo[am_clip]=0;P_GiveAmmo(p,am_clip,1);if(p->ammo[am_clip]!=clipammo[am_clip])I_Error("UV II doubled ammo");
        p->armorpoints=p->armortype=0;p->powers[pw_invulnerability]=0;p->cheats=0;P_DamageMobj(p->mo,NULL,NULL,20);if(p->health!=80)I_Error("UV II changed player damage");
        G_InitNew(sk_ultraviolence2,1,1);if(states[S_SARG_RUN1].tics!=(normalTics>>1))I_Error("Repeated UV II compounded fast timing");
        G_SaveGame(4,"Ultra Violence II test");{extern void G_DoSaveGame(void);extern boolean sendsave;sendsave=false;G_DoSaveGame();}
        G_InitNew(sk_hard,1,1);if(G_FastMonsters()||states[S_SARG_RUN1].tics!=normalTics||mobjinfo[MT_TROOPSHOT].speed!=normalImp)I_Error("Returning to UV left fast state enabled");
        G_LoadGame("doomsav4.dsg");G_DoLoadGame();if(gameskill!=sk_ultraviolence2||!G_FastMonsters()||respawnmonsters||states[S_SARG_RUN1].tics!=(normalTics>>1))I_Error("Save/load lost fast-only difficulty");remove("doomsav4.dsg");
        G_InitNew(sk_nightmare,1,1);if(!respawnmonsters||!G_FastMonsters()||states[S_SARG_RUN1].tics!=(normalTics>>1))I_Error("Nightmare behavior changed");
        G_InitNew(sk_hard,1,1);fastparm=true;G_InitNew(sk_hard,1,1);G_InitNew(sk_hard,1,1);if(!G_FastMonsters()||respawnmonsters||states[S_SARG_RUN1].tics!=(normalTics>>1))I_Error("Command-line fast behavior regressed");
        fastparm=false;G_InitNew(sk_hard,1,1);if(G_FastMonsters()||states[S_SARG_RUN1].tics!=normalTics)I_Error("Fast option did not restore original cadence");
        puts("PASS Ultra-Violence II: menu selection, identical UV population/damage/ammo, fast behavior, no respawns, idempotent transitions, save/load, original Nightmare and -fast");I_Quit();return;
    }
    if(getenv("DOOM_TEST_NETMODE_RESPAWN")){
        extern void P_DeathThink(player_t*),G_DoReborn(int);
        if(gamestate!=GS_LEVEL||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;
        if(getenv("DOOM_CAPTURE_DEATHPACK")){
            static int frames;
            if(++frames==1){g_localrespawn=1;player_t *p=&players[0];fixed_t x=p->mo->x,y=p->mo->y;
                unsigned a=p->mo->angle>>ANGLETOFINESHIFT;
                p->mo->x+=FixedMul(70*FRACUNIT,finecosine[a]);p->mo->y+=FixedMul(70*FRACUNIT,finesine[a]);P_DropDeathPack(p);p->mo->x=x;p->mo->y=y;
                extern int I_TestDeathPackModel(void);if(!I_TestDeathPackModel())I_Error("Backpack mesh fixture failed");}
            if(frames==8)I_Render3DScreenshotTo("netmode-backpack.png");if(frames>9)I_Quit();return;
        }
        if(g_localrespawn||netgame||deathmatch)I_Error("Netmode must start as local/off");
        if(getenv("DOOM_TEST_MAP")&&gamemap!=atoi(getenv("DOOM_TEST_MAP")))I_Error("Wrong netmode test map");
        printf("Netmode test E%dM%d, start angle %d\n",gameepisode,gamemap,playerstarts[0].angle);
        player_t *p=&players[0];fixed_t sx=(fixed_t)playerstarts[0].x*FRACUNIT,sy=(fixed_t)playerstarts[0].y*FRACUNIT;
        unsigned serial=r_levelserial;int time=leveltime,room=numsectors-1;
        sectors[room].lightlevel^=1;int light=sectors[room].lightlevel;
        g_localrespawn=1;p->cards[it_bluecard]=true;p->cards[it_redskull]=true;
        for(int blocked=0;blocked<2;++blocked){
            mobj_t *old=p->mo;P_UnsetThingPosition(old);old->x=sx+96*FRACUNIT;old->y=sy;P_SetThingPosition(old);
            p->weaponowned[wp_missile]=p->weaponowned[wp_plasma]=true;
            p->ammo[am_misl]=17;p->ammo[am_cell]=123;
            p->backpack=true;for(int a=0;a<NUMAMMO;++a)p->maxammo[a]=maxammo[a]*2;
            P_DamageMobj(old,NULL,NULL,10000);
            mobj_t *pack=NULL;for(thinker_t *t=thinkercap.next;t!=&thinkercap;t=t->next)if(t->function.acp1==(actionf_p1)P_MobjThinker&&P_IsDeathPack((mobj_t*)t))pack=(mobj_t*)t;
            if(!pack||pack->x!=old->x||pack->y!=old->y||(pack->flags&MF_COUNTITEM))I_Error("Netmode death did not leave equipment at death position");
            if(p->playerstate!=PST_DEAD)I_Error("Netmode fixture did not die");
            mobj_t *blocker=blocked?P_SpawnMobj(sx,sy,ONFLOORZ,MT_TROOP):NULL;
            int kills=p->killcount,items=p->itemcount,secrets=p->secretcount;
            p->cmd.buttons=BT_USE;P_DeathThink(p);
            if(p->playerstate!=PST_REBORN)I_Error("Use did not request netmode respawn");
            G_DoReborn(0);
            if(gameaction!=ga_nothing||r_levelserial!=serial||leveltime!=time||sectors[room].lightlevel!=light)I_Error("Netmode reloaded/reset the world");
            if(netgame||deathmatch||p->mo==old||old->player||p->playerstate!=PST_LIVE||p->health!=100||p->readyweapon!=wp_pistol)I_Error("Netmode did not create a fresh local player");
            if(p->mo->x!=sx||p->mo->y!=sy||!p->cards[it_bluecard]||!p->cards[it_redskull])I_Error("Netmode lost the map start or collected keys");
            if(p->itemcount!=items||p->secretcount!=secrets||p->killcount!=kills+(blocked?1:0))I_Error("Netmode reset level progress");
            if(blocker&&blocker->health>0)I_Error("Monster camping the spawn was not cleared");
            if(!blocked){
                unsigned dir=((playerstarts[0].angle/45)&7)*(FINEANGLES/8);
                int fog=0;
                for(thinker_t *t=thinkercap.next;t!=&thinkercap;t=t->next){
                    if(t->function.acp1!=(actionf_p1)P_MobjThinker)continue;
                    mobj_t *m=(mobj_t*)t;
                    if(m->type==MT_TFOG&&m->x==sx+20*finecosine[dir]&&m->y==sy+20*finesine[dir])fog=1;
                }
                if(!fog)I_Error("Missing respawn fog in front of player start");
            }
            pack->z=p->mo->z;P_TouchSpecialThing(pack,p->mo);
            if(!p->weaponowned[wp_missile]||!p->weaponowned[wp_plasma]||p->ammo[am_misl]!=17||p->ammo[am_cell]!=123||!p->backpack||P_IsDeathPack(pack))I_Error("Dropped equipment did not restore exactly");
        }
        // Preserve drops through disk saves and keep overflow until a later touch.
        p->ammo[am_misl]=19;P_DropDeathPack(p);
        mobj_t *rewindPack=NULL;for(thinker_t *t=thinkercap.next;t!=&thinkercap;t=t->next)if(t->function.acp1==(actionf_p1)P_MobjThinker&&P_IsDeathPack((mobj_t*)t))rewindPack=(mobj_t*)t;
        P_RewindClear();p_rewind=1;P_RewindCapture();
        rewindPack->z=p->mo->z;P_TouchSpecialThing(rewindPack,p->mo);P_Ticker();P_RewindCapture();
        P_RewindKey(1);if(!P_RewindTicker()||!P_IsDeathPack(rewindPack)||p->ammo[am_misl]!=19)I_Error("Rewind lost backpack or inventory");
        P_RewindKey(0);P_RewindTicker();P_RewindClear();
        G_SaveGame(4,"Netmode backpack test");{extern void G_DoSaveGame(void);extern boolean sendsave;sendsave=false;G_DoSaveGame();}
        g_localrespawn=0;G_LoadGame("doomsav4.dsg");G_DoLoadGame();p=&players[0];
        if(!g_localrespawn)I_Error("Save lost netmode");
        mobj_t *savedPack=NULL;for(thinker_t *t=thinkercap.next;t!=&thinkercap;t=t->next)if(t->function.acp1==(actionf_p1)P_MobjThinker&&P_IsDeathPack((mobj_t*)t))savedPack=(mobj_t*)t;
        if(!savedPack)I_Error("Save lost dropped backpack inventory");
        savedPack->z=p->mo->z;p->ammo[am_misl]=p->maxammo[am_misl];P_TouchSpecialThing(savedPack,p->mo);
        if(!P_IsDeathPack(savedPack))I_Error("Full ammo discarded remaining backpack ammo");
        p->ammo[am_misl]=0;P_TouchSpecialThing(savedPack,p->mo);
        if(p->ammo[am_misl]!=19||P_IsDeathPack(savedPack))I_Error("Partial backpack did not preserve remaining ammo");
        remove("doomsav4.dsg");
        p->ammo[am_misl]=0;mobj_t *normalPack=P_SpawnMobj(p->mo->x,p->mo->y,p->mo->z,MT_MISC24);P_TouchSpecialThing(normalPack,p->mo);
        if(p->ammo[am_misl]!=clipammo[am_misl])I_Error("Normal Doom backpack pickup changed");
        extern int I_TestDeathPackModel(void);if(!I_TestDeathPackModel())I_Error("Embedded backpack model failed");
        g_localrespawn=0;P_DamageMobj(p->mo,NULL,NULL,10000);p->cmd.buttons=BT_USE;P_DeathThink(p);G_DoReborn(0);
        if(gameaction!=ga_loadlevel)I_Error("Netmode off did not restore normal restart");
        puts("PASS netmode respawn: actual death and Use, original map start, persistent world/progress/keys, recoverable equipment, partial ammo, rewind, disk save/load, ordinary pickups, embedded model, fresh player, occupied start, no networking and normal off behavior");I_Quit();return;
    }
    if(getenv("DOOM_TEST_KAMEHAMEHA")){
        static int frame=0;if(gamestate!=GS_LEVEL||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;
        if(++frame==1){extern void I_TestKamehameha(void);I_TestKamehameha();}
        if(getenv("DOOM_KAME_LIVE")){
            extern float I_KamehamehaLiveTime(int);static int shots;float time=I_KamehamehaLiveTime(0);
            if(time>=4&&!(shots&1)){I_Render3DScreenshotTo("charge.png");shots|=1;}
            if(time>=10.5f&&!(shots&2)){I_Render3DScreenshotTo("beam.png");shots|=2;}
            if(time>=14.5f&&!(shots&4)){I_Render3DScreenshotTo("impact.png");shots|=4;}
            if(time>=17.35f){I_KamehamehaLiveTime(1);I_Quit();}return;
        }
        if(frame==4)I_Render3DScreenshotTo("kamehameha.png");
        if(frame==6){puts("PASS Kamehameha timed charge, travelling beam, impact, tail, ammo, cancellation and cheat guards");I_Quit();}return;
    }
    if(getenv("DOOM_TEST_QUIET_HIGHLIGHTS")){
        static int started,elapsed;
        if(!started&&gamestate==GS_LEVEL&&players[0].mo){
            started=1;testQuietHighlights();return;
        }
        if(gamestate==GS_INTERMISSION){
            extern int WI_HighlightIndex(void);
            extern void WI_Ticker(void);
            if(!elapsed && (strcmp(hl_cards[0].title,"THE ONE THAT GOT AWAY") ||
               hl_cards[0].types[0]!=MT_HEAD || hl_cards[0].death))I_Error("Survivor card mismatch");
            players[0].cmd.buttons=++elapsed==2?BT_ATTACK:0;
            WI_Ticker();
            if(elapsed==50){
                if(WI_HighlightIndex()!=0)I_Error("Missing survivor card");
                I_Render3DScreenshotTo("survivor.png");
            }
            if(elapsed==53){puts("PASS quiet highlights");I_Quit();}
        }
        return;
    }
    if(getenv("DOOM_TEST_HIGHLIGHTS")){
        static int started,elapsed;
        if(!started&&gamestate==GS_LEVEL&&players[0].mo){
            started=1;
            player_t *p=&players[0];
            p->cheats|=CF_GODMODE;
            mobj_t test={0};test.flags=MF_COUNTKILL;test.health=20;
            test.x=p->mo->x+64*FRACUNIT;test.y=p->mo->y;
            test.type=gamemode==commercial?MT_CHAINGUY:MT_TROOP;
            int hp=p->health;p->health=3;
            HL_Damage(p->mo,&test,&test,97);p->health=hp;
            HL_Remove(&test); // The three victims are distinct from the attacker.
            HL_Shot(gamemode==commercial?wp_supershotgun:wp_shotgun,0);
            int types[]={MT_TROOP,MT_POSSESSED,MT_SHOTGUY};
            for(int j=0;j<3;j++){
                test.type=types[j];HL_Damage(&test,p->mo,p->mo,30);
            }
            HL_End();HL_Remove(&test);HL_Rewind(0);leveltime=10000;
            if(getenv("DOOM_TALLY_FILM")){
                extern boolean singletics;
                singletics=true;
                p->killcount=3;totalkills=5;
            }
            G_ExitLevel();return;
        }
        if(gamestate==GS_INTERMISSION){
            if(++elapsed==2){
                if(hl_count!=3||hl_cards[0].types[0]!=(gamemode==commercial?MT_CHAINGUY:MT_TROOP)||
                   hl_cards[1].count!=3||hl_cards[2].tone!=2)I_Error("Unexpected highlights %d %s %s %s",hl_count,hl_cards[0].title,hl_cards[1].title,hl_cards[2].title);
            }
            extern int WI_HighlightIndex(void);
            extern void WI_Ticker(void);
            static int seen=-1,age,skip;
            int film=getenv("DOOM_TALLY_FILM")!=NULL;
            if(!film){
                players[0].cmd.buttons=elapsed==2?BT_ATTACK:skip||elapsed==5?BT_USE:0;
                WI_Ticker();
                players[0].cmd.buttons=0;
            }
            int current=WI_HighlightIndex();
            if(!film&&elapsed==5&&current!=0)I_Error("Advance skipped first card");
            if(film){
                static char framePath[64];
                snprintf(framePath,sizeof framePath,"tally-%04d.png",elapsed);
                I_Render3DScreenshotTo(framePath);
                if(seen==2&&current==-1){puts("PASS tally film");I_Quit();return;}
            }
            if(skip){
                if(current!=-1)I_Error("Tally skip regression");
                if(gamemode!=commercial&&gamemap==8){
                    for(int i=0;i<10;i++)WI_Ticker();
                    if(gameaction!=ga_victory)I_Error("Missing episode finale");
                }
                puts("PASS run highlights");I_Quit();return;
            }
            if(current!=seen){
                if(current!=seen+1)I_Error("Tally order regression");
                if(film && seen>=0 && age!=5*TICRATE)I_Error("Wrong card duration %d",age);
                seen=current;age=0;
            }
            if(current>=0&&++age==(current==0?65:17)&&!film){
                const char *names[]={"danger.png","triple.png","rewind.png"};
                I_Render3DScreenshotTo(names[current]);
                if(current==2)skip=1;
            }
            if(elapsed>1100)I_Error("Tally never reached all highlights");
        }
        return;
    }
    if(getenv("DOOM_TEST_CONSOLE")){
        static int frame=0;if(gamestate!=GS_LEVEL||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;
        if(++frame==1){extern int I_TestConsoleControls(void);if(!I_TestConsoleControls())I_Error("Console controls regression");puts("PASS SDL console toggle, text, Tab commands, history, cheats, guards, clear, close and pause restoration");I_Render3DConsoleToggle();I_Render3DSettingsKey(SDL_SCANCODE_TAB,0);}
        if(frame==4)I_Render3DScreenshotTo("console.png");
        if(frame==6){I_Render3DSettingsKey(SDL_SCANCODE_ESCAPE,0);I_Quit();}return;
    }
    if(getenv("DOOM_TEST_SPIDER_GUARDIANS")){test_spider_guardians();return;}
    if(getenv("DOOM_TEST_BOSS_PHASE")){test_boss_phase();return;}
    if(getenv("DOOM_TEST_BOSS_HEALTH")){
        extern void I_TestBossOptions(int,int);
        static int phase=0,expected=0;
        if(gamestate!=GS_LEVEL||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;
        player_t *p=&players[0];int type=gameepisode==1?MT_BRUISER:gameepisode==2?MT_CYBORG:MT_SPIDER;
        int current,maximum;const char *name;
        if(!phase){
            if(p_bossammo)I_Error("Ammo boss health not off by default");
            I_TestBossOptions(1,1);p->cheats|=CF_GODMODE;
            player_t sample=*p;memset(sample.ammo,0,sizeof(sample.ammo));memset(sample.weaponowned,0,sizeof(sample.weaponowned));
            sample.weaponowned[wp_pistol]=sample.weaponowned[wp_chaingun]=true;sample.ammo[am_clip]=100;
            if(P_BossAmmoBudget(&sample,type)!=400)I_Error("Boss bullets double counted shared ammo");
            sample.ammo[am_clip]=0;sample.weaponowned[wp_shotgun]=sample.weaponowned[wp_supershotgun]=true;sample.ammo[am_shell]=3;
            if(P_BossAmmoBudget(&sample,type)!=108)I_Error("Boss shell budget wrong");
            memset(sample.ammo,0,sizeof(sample.ammo));sample.weaponowned[wp_bfg]=true;sample.ammo[am_cell]=39;
            if(P_BossAmmoBudget(&sample,type))I_Error("Unusable BFG cells counted");
            sample.weaponowned[wp_plasma]=true;sample.ammo[am_cell]=41;
            if(P_BossAmmoBudget(&sample,type)!=1269)I_Error("Boss BFG/plasma budget wrong");
            memset(p->ammo,0,sizeof(p->ammo));memset(p->weaponowned,0,sizeof(p->weaponowned));
            p->weaponowned[wp_pistol]=p->weaponowned[wp_shotgun]=p->weaponowned[wp_missile]=true;
            p->ammo[am_clip]=100;p->ammo[am_shell]=20;p->ammo[am_misl]=10;p->ammo[am_cell]=40;
            // Isolate map supplies, then place known pickups far outside this room.
            for(thinker_t *t=thinkercap.next,*next;t!=&thinkercap;t=next){next=t->next;
                if(t->function.acp1==(actionf_p1)P_MobjThinker&&(((mobj_t*)t)->flags&MF_SPECIAL))P_RemoveMobj((mobj_t*)t);}
            mobj_t *clip=boss_pickup(SPR_CLIP,0);boss_pickup(SPR_CLIP,1);boss_pickup(SPR_AMMO,0);
            boss_pickup(SPR_SHEL,0);boss_pickup(SPR_SBOX,0);boss_pickup(SPR_ROCK,0);boss_pickup(SPR_BROK,0);
            boss_pickup(SPR_CELL,0);boss_pickup(SPR_CELP,0);boss_pickup(SPR_BPAK,0);
            boss_pickup(SPR_SHOT,0);boss_pickup(SPR_MGUN,1);boss_pickup(SPR_PLAS,0);
            mobj_t *decoy=boss_pickup(SPR_AMMO,0);decoy->flags&=~MF_SPECIAL;
            expected=gameepisode==1?1832:1320;
            if(P_BossEncounterBudget(p,type)!=expected)I_Error("Carried-only bonus wrong: %d != %d",P_BossEncounterBudget(p,type),expected);
            skill_t oldskill=gameskill;gameskill=sk_baby;
            if(P_BossEncounterBudget(p,type)!=expected)I_Error("Map ammo affected carried-only bonus");
            gameskill=sk_nightmare;
            if(P_BossEncounterBudget(p,type)!=expected)I_Error("Nightmare map ammo affected carried-only bonus");
            gameskill=oldskill;
            P_UnsetThingPosition(clip);clip->x=p->mo->x;clip->y=p->mo->y;clip->z=p->mo->z;P_SetThingPosition(clip);
            P_TouchSpecialThing(clip,p->mo);
            if(p->ammo[am_clip]!=110||P_BossEncounterBudget(p,type)!=expected+40)I_Error("Collected pickup counted twice");
            p->ammo[am_clip]=100;boss_pickup(SPR_CLIP,0);
            mobj_t *boss[2];int count=gameepisode==1?2:1,base=mobjinfo[type].spawnhealth;
            for(int n=0;n<count;++n)boss[n]=P_SpawnMobj(p->mo->x+(128+n*160)*FRACUNIT,p->mo->y,p->mo->z,type);
            P_BossHealthLoad(NULL,0);p_bossammo=0;P_DamageMobj(boss[0],p->mo,p->mo,5);
            if(boss[0]->health!=base-5||!P_BossHealthView(&current,&maximum,&name)||maximum!=base*count)I_Error("Classic boss health or independent bar changed");
            boss[0]->health=base;P_BossHealthLoad(NULL,0);p_bossammo=1;
            P_BossHealthHit(boss[0],p->mo,10);
            if(!P_BossHealthView(&current,&maximum,&name)||maximum!=(gameepisode==1?3893:2805))I_Error("Legacy clean-run boss calculation changed");
            for(int n=0;n<count;++n)boss[n]->health=base;
            P_BossHealthLoad(NULL,0);p_bossammo=2;P_BossHealthHit(boss[0],p->mo,10);
            if(!P_BossHealthView(&current,&maximum,&name)||maximum!=(gameepisode==1?10820:9188))I_Error("Legacy 75 percent map-total clean run changed");
            for(int n=0;n<count;++n)boss[n]->health=base;
            P_BossHealthLoad(NULL,0);p_bossammo=3;P_BossHealthHit(boss[0],p->mo,10);
            if(!P_BossHealthView(&current,&maximum,&name)||maximum!=(gameepisode==1?5770:4900))I_Error("Legacy 40 percent combined clean run changed");
            for(int n=0;n<count;++n)boss[n]->health=base;
            P_BossHealthLoad(NULL,0);p_bossammo=4;P_BossHealthHit(boss[0],p->mo,10);
            if(!P_BossHealthView(&current,&maximum,&name)||maximum!=(gameepisode==1?4429:3693))I_Error("Legacy weighted-map clean run changed");
            for(int n=0;n<count;++n)boss[n]->health=base;
            P_BossHealthLoad(NULL,0);p_bossammo=5;expected+=base*count;
            int oldmap=gamemap;gamemap=7;P_BossHealthHit(boss[0],p->mo,10);gamemap=oldmap;
            netgame=true;P_BossHealthHit(boss[0],p->mo,10);netgame=false;
            demoplayback=true;P_BossHealthHit(boss[0],p->mo,10);demoplayback=false;
            demorecording=true;P_BossHealthHit(boss[0],p->mo,10);demorecording=false;
            {extern int arcade_active;arcade_active=1;P_BossHealthHit(boss[0],p->mo,10);arcade_active=0;}
            P_BossHealthHit(boss[0],NULL,10);P_BossHealthHit(boss[0],p->mo,0);
            if(P_BossHealthView(&current,&maximum,&name)||boss[0]->health!=base)I_Error("Boss guard activated encounter");
            p_rewind=1;P_RewindClear();P_RewindCapture();
            P_DamageMobj(boss[0],p->mo,p->mo,10);
            if(!P_BossHealthView(&current,&maximum,&name)||maximum!=expected||current!=expected-10)I_Error("First hit did not set base HP plus 40 percent carried ammo");
            if(count==2&&abs(boss[0]->health+10-boss[1]->health)>1)I_Error("Bruiser Brothers pool not split equally");
            if(count==2){int a,b,am,bm;if(!P_BossHealthBar(0,&a,&am)||!P_BossHealthBar(1,&b,&bm)||am+bm!=expected||a+b!=expected-10||am!=a+10||bm!=b)I_Error("Baron individual bars do not share the one weighted ammo total");}

            ++leveltime;P_RewindCapture();P_RewindKey(1);P_RewindTicker();P_RewindKey(0);P_RewindTicker();
            if(P_BossHealthView(&current,&maximum,&name)||boss[0]->health!=base)I_Error("Rewind did not undo first-hit boss calculation");
            p=&players[0];p->ammo[am_clip]+=10;expected+=40;
            P_DamageMobj(boss[0],p->mo,p->mo,10);
            memset(p->ammo,0,sizeof(p->ammo));P_DamageMobj(boss[count-1],p->mo,p->mo,7);
            if(!P_BossHealthView(&current,&maximum,&name)||maximum!=expected||current!=expected-17)I_Error("Boss HP recalculated after another hit");
            G_SaveGame(4,"Boss health test");{extern void G_DoSaveGame(void);extern boolean sendsave;sendsave=false;G_DoSaveGame();}
            P_BossHealthLoad(NULL,0);G_LoadGame("doomsav4.dsg");G_DoLoadGame();phase=1;return;
        }
        if(phase==1){
            if(!P_BossHealthView(&current,&maximum,&name)||maximum!=expected||current!=expected-17)I_Error("Boss health save/load lost encounter lock or bar maximum");
            if(strcmp(name,gameepisode==1?"BRUISER BROTHERS":gameepisode==2?"THE CYBERDEMON":"THE SPIDER MASTERMIND"))I_Error("Wrong boss bar name");
            mobj_t *boss=NULL;
            for(thinker_t *t=thinkercap.next;t!=&thinkercap;t=t->next)if(t->function.acp1==(actionf_p1)P_MobjThinker&&((mobj_t*)t)->type==type&&((mobj_t*)t)->health>0){boss=(mobj_t*)t;break;}
            if(!boss)I_Error("Saved boss missing");P_DamageMobj(boss,p->mo,p->mo,5);
            if(!P_BossHealthView(&current,&maximum,&name)||maximum!=expected||current!=expected-22)I_Error("Loaded boss recalculated with empty ammo");
            {int a,b,am,bm;if(!P_BossHealthBar(0,&a,&am))I_Error("Loaded individual boss bar missing");
             if(gameepisode==1){
                if(!P_BossHealthBar(1,&b,&bm)||am+bm!=expected||a+b!=expected-22)I_Error("Save/load lost separate Baron maxima");
                int health=boss->health;boss->health=0;
                if(!P_BossHealthBar(0,&a,&am)||a!=0||!P_BossHealthBar(1,&b,&bm)||b<=0)I_Error("One dead Baron must leave an empty independent bar");
                boss->health=health;
                unsigned char legacy[20];int state[4]={gameepisode,gamemap,1,expected};memcpy(legacy,"BHP1",4);memcpy(legacy+4,state,16);
                if(P_BossHealthLoad(legacy,20)!=20||!P_BossHealthBar(0,&a,&am)||!P_BossHealthBar(1,&b,&bm)||am+bm!=expected||a+b!=expected-22)I_Error("Legacy boss checkpoint bars failed");
             }else if(am!=expected||a!=expected-22||P_BossHealthBar(1,&b,&bm))I_Error("Single boss has wrong bar count");}
            remove("doomsav4.dsg");
            printf("PASS boss health E%dM%d: 40 percent carried/map ammo, pickups and skill amounts, shared pool, names, first-hit lock, legacy replay, save/load, rewind\n",gameepisode,gamemap);
            I_Render3DScreenshotTo("boss-health.png");phase=2;return;
        }
        I_Quit();return;
    }
    if(getenv("DOOM_TEST_BOOMSTICK")){
        static int phase,start,ammo;player_t *p=&players[consoleplayer];
        if(gamestate!=GS_LEVEL||!p->mo||(R_RewindReady&&!R_RewindReady()))return;
        if(!phase){
            const char *code="johnromeroboomstick";event_t e={ev_keydown,0,0,0};
            p->weaponowned[wp_supershotgun]=false;
            int armor=p->armorpoints;boolean cards[NUMCARDS];memcpy(cards,p->cards,sizeof(cards));
            for(int guard=0;guard<4;++guard){
                extern int arcade_active;
                if(guard==0)netgame=true;else if(guard==1)demoplayback=true;else if(guard==2)demorecording=true;else arcade_active=1;
                for(const char *s=code;*s;++s){e.data1=*s;ST_Responder(&e);}
                netgame=demoplayback=demorecording=false;
                arcade_active=0;
                if(p->weaponowned[wp_supershotgun])I_Error("Boomstick bypassed a replay/network guard");
            }
            // Exercise the real SDL path: C is also the right-lean binding.
            {extern void I_TestGuideKeyInput(int,int,int);extern void D_ProcessEvents(void);
             for(const char *s=code;*s;++s){int scan=SDL_GetScancodeFromKey((SDL_Keycode)*s,NULL);
                I_TestGuideKeyInput(scan,1,0);I_TestGuideKeyInput(scan,0,0);D_ProcessEvents();}}
            if(getenv("DOOM_TEST_BOOMSTICK_MISSING")){
                if(p->weaponowned[wp_supershotgun]||P_SuperShotgunAvailable())I_Error("SSG enabled without resources");
                puts("PASS missing SSG resources fail safely");I_Quit();return;
            }
            if(!P_SuperShotgunAvailable()||!p->weaponowned[wp_supershotgun]||p->pendingweapon!=wp_supershotgun||p->ammo[am_shell]<20)I_Error("Boomstick cheat did not grant and equip SSG");
            if(armor!=p->armorpoints||memcmp(cards,p->cards,sizeof(cards)))I_Error("Boomstick changed armor or keys");
            if(!sprites[SPR_POSS].numframes||!sprites[SPR_PUNG].numframes)I_Error("SSG import removed original sprites");
            if(gamemode!=commercial&&W_CheckNumForName("MAP01")>=0)I_Error("SSG imported Doom II maps");
            p->cheats|=CF_GODMODE;phase=1;start=gametic;return;
        }
        if(phase==1&&gametic-start>45){
            if(p->readyweapon!=wp_supershotgun)I_Error("SSG did not finish equipping");
            ammo=p->ammo[am_shell];key(ev_keydown,KEY_RCTRL);phase=2;start=gametic;return;
        }
        if(phase==2&&gametic-start>5){key(ev_keyup,KEY_RCTRL);phase=3;start=gametic;return;}
        if(phase==3&&gametic-start>70){
            if(p->ammo[am_shell]!=ammo-2)I_Error("SSG did not fire exactly two shells");
            p->readyweapon=wp_pistol;p->pendingweapon=wp_nochange;P_SetupPsprites(p);
            p->cmd.buttons=BT_CHANGE|(wp_shotgun<<BT_WEAPONSHIFT);P_PlayerThink(p);p->cmd.buttons=0;
            if(p->pendingweapon!=wp_supershotgun)I_Error("Shotgun key did not select owned SSG");
            p->pendingweapon=wp_supershotgun;
            G_SaveGame(4,"Boomstick test");{extern void G_DoSaveGame(void);extern boolean sendsave;sendsave=false;G_DoSaveGame();}
            G_LoadGame("doomsav4.dsg");G_DoLoadGame();phase=4;start=gametic;return;
        }
        if(phase==4&&gametic-start>45){
            if(!p->weaponowned[wp_supershotgun]||p->ammo[am_shell]!=ammo-2)I_Error("SSG save/load lost ownership or ammo");
            if(p->readyweapon!=wp_supershotgun)I_Error("Saved SSG did not equip");
            puts("PASS typed boomstick cheat, guards, original sprites/maps, equip, firing/reload, weapon selection and save/load");
            I_Render3DScreenshotTo("doom1-boomstick.png");phase=5;return;
        }
        if(phase==5)I_Quit();return;
    }
    // Keep an identical saved camera and geometry for paired 1.0/2.0
    // material captures; -rendercheck owns the screenshot and exit.
    if(getenv("DOOM_TEST_SAVED_DOOR_LAG")){
        static int start=-1,use=0,capture=0;
        if(gamestate!=GS_LEVEL||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;
        if(start<0){start=gametic;players[0].cheats|=CF_GODMODE;
            printf("DOORLAG start %.1f %.1f %.1f angle %u\n",players[0].mo->x/(float)FRACUNIT,players[0].mo->y/(float)FRACUNIT,players[0].mo->z/(float)FRACUNIT,players[0].mo->angle);}
        int elapsed=gametic-start;
        const int times[]={30,120,240};
        if(use<3&&elapsed>=times[use]){printf("DOORLAG use %d tic %d\n",use,gametic);P_UseLines(&players[0]);++use;}
        if(getenv("DOOM_TEST_SAVED_DOOR_CAPTURE")&&capture==0&&elapsed>=15){I_Render3DScreenshotTo("door-before.png");++capture;}
        int duration=getenv("DOOM_TEST_SAVED_DOOR_TICS")?atoi(getenv("DOOM_TEST_SAVED_DOOR_TICS")):360;
        if(elapsed>=duration){puts("PASS saved door lag playback");I_Quit();}
        return;
    }
    if(getenv("DOOM_TEST_REWIND_SAVED_LAG")){
        static int start=-1,phase,lastRewind=-1;
        if(gamestate!=GS_LEVEL||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;
        if(start<0){start=gametic;p_rewind=1;P_RewindClear();players[0].cheats|=CF_GODMODE;}
        int elapsed=gametic-start;
        if(!phase){
            if(!getenv("DOOM_TEST_REWIND_SAVED_NO_FIRE")&&(elapsed==30||elapsed==65||elapsed==100||elapsed==135))P_SpawnPlayerMissile(players[0].mo,MT_ROCKET);
            if(elapsed>=180){phase=1;P_RewindKey(1);puts("REWIND saved fixture: begin holding Z");}
        }else if(phase==1){
            // Hidden windows release physical keys. Drive the simulation
            // key here as the existing live rewind fixture does; two undo
            // steps offset any forward tick before this callback.
            if(lastRewind!=gametic){lastRewind=gametic;P_RewindKey(1);P_RewindTicker();P_RewindTicker();}
            if(elapsed>=300){P_RewindKey(0);phase=2;puts("REWIND saved fixture: released Z");}
        }
        else if(phase==2&&elapsed>=335){puts("PASS saved rewind lag playback");I_Quit();}
        return;
    }
    if(getenv("DOOM_TEST_CRATER_COLOUR")){
        static int placed;
        if(!placed&&getenv("DOOM_TEST_CRATER_COLOUR_NEW")&&gamestate==GS_LEVEL&&players[0].mo){
            extern int p_destruction2;extern boolean P_TeleportMove(mobj_t*,fixed_t,fixed_t);
            mobj_t* m=players[0].mo;float x=m->x/(float)FRACUNIT,y=m->y/(float)FRACUNIT,z=m->z/(float)FRACUNIT+40;
            float hit[6],best[6],distance=1;int owner=0;
            const float dirs[4][2]={{1,0},{0,1},{-1,0},{0,-1}};
            for(int d=0;d<4;++d){float f=SV_Trace(x,y,z,dirs[d][0]*2048,dirs[d][1]*2048,0,hit,&owner);
                if(f<1){extern int D2_Surface(float,float,float,float,float,float,int*);int texture=-1;char name[9]={};
                    D2_Surface(hit[0],hit[1],hit[2],hit[3],hit[4],hit[5],&texture);if(texture>0)R_TextureName(texture,name);
                    // A brown wall exposes hue loss that a grey fixture hides.
                    if(strstr(name,"STAR")||strstr(name,"BROWN"))f*=.01f;
                }
                if(f<distance){distance=f;memcpy(best,hit,sizeof(best));}}
            if(distance>=1)I_Error("No colour fixture wall");
            // Same physical crater in both renders; only the material varies.
            extern int p_keydoorshield,p_switchdoorshield;
            int variant=p_destruction2,keyShield=p_keydoorshield,switchShield=p_switchdoorshield;
            int before=SV_SaveSize();p_keydoorshield=p_switchdoorshield=0;
            p_destruction2=0;SV_Impact(best,0,24);p_destruction2=variant;
            p_keydoorshield=keyShield;p_switchdoorshield=switchShield;
            if(SV_SaveSize()<=before)I_Error("Colour fixture did not create its crater at %.1f %.1f %.1f",best[0],best[1],best[2]);
            P_TeleportMove(m,(fixed_t)((best[0]+best[3]*72)*FRACUNIT),(fixed_t)((best[1]+best[4]*72)*FRACUNIT));
            m->z=m->floorz;m->angle=R_PointToAngle2(m->x,m->y,(fixed_t)(best[0]*FRACUNIT),(fixed_t)(best[1]*FRACUNIT));
            players[0].viewz=m->z+players[0].viewheight;placed=1;
        }
        return;
    }
    if(getenv("DOOM_TEST_THIRD_ROCKET")){
        if(gamestate!=GS_LEVEL||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;
        sector_t* sector=&sectors[26];line_t* face=NULL;
        for(int n=0;n<sector->linecount;++n){line_t* l=sector->lines[n];if(l->backsector==sector&&l->special==1){face=l;break;}}
        if(!face)I_Error("Missing third-rocket fixture");
        {extern void I_TestIndependentDoorSparks(int);I_TestIndependentDoorSparks(26);}
        float dx=face->dx/(float)FRACUNIT,dy=face->dy/(float)FRACUNIT,len=hypotf(dx,dy);
        mobj_t rocket={0};rocket.type=MT_ROCKET;rocket.target=players[0].mo;
        rocket.x=(fixed_t)(((double)face->v1->x+face->v2->x)*.5+dy/len*64*FRACUNIT);
        rocket.y=(fixed_t)(((double)face->v1->y+face->v2->y)*.5-dx/len*64*FRACUNIT);
        rocket.z=sector->floorheight+48*FRACUNIT;rocket.height=8*FRACUNIT;
        {extern void I_TestDoorDestructionOptions(int,int);
         I_TestDoorDestructionOptions(0,0);
         for(int shot=0;shot<3;++shot)P_RocketDoorImpact(&rocket,face);
         if(sector->rocketdoorhits||P_D2BreakDoor(26)||sector->specialdata)I_Error("2.0 ignores disabled door options at 500 percent wall damage");
         int pristine=SV_SaveSize();
         {float hit[6];int owner;float f=SV_Trace(rocket.x/(float)FRACUNIT,rocket.y/(float)FRACUNIT,rocket.z/(float)FRACUNIT,-dy/len*128,dx/len*128,0,hit,&owner);
          printf("Door option baseline ray %.3f sector ceiling %d\n",f,sector->ceilingheight/FRACUNIT);if(f>=.99f)I_Error("Door option fixture starts with an open ray");SV_Impact(hit,owner,2);}
         for(int shot=0;shot<3;++shot){
             extern void SV_FinishDestruction(void);
             mobj_t* missile=P_SpawnMobj(rocket.x,rocket.y,rocket.z,MT_ROCKET);missile->target=players[0].mo;
             missile->momx=(fixed_t)(-dy/len*128*FRACUNIT);missile->momy=(fixed_t)(dx/len*128*FRACUNIT);
             SV_Missile(missile);SV_FinishDestruction();
             for(int tick=0;tick<8;++tick){++leveltime;SV_Tick();}
             {float hit[6];int owner;float f=SV_Trace(rocket.x/(float)FRACUNIT,rocket.y/(float)FRACUNIT,rocket.z/(float)FRACUNIT,-dy/len*128,dx/len*128,0,hit,&owner);printf("Door option shot %d ray %.3f ceiling %d\n",shot+1,f,sector->ceilingheight/FRACUNIT);}
         }
         if(sector->rocketdoorhits||sector->specialdata)I_Error("2.0 rocket craters bypass disabled door options");
         if(SV_SaveSize()!=pristine)I_Error("Door accumulated partial crater damage with Breachable doors off");
         {float hit[6];int owner;
          if(SV_Trace(rocket.x/(float)FRACUNIT,rocket.y/(float)FRACUNIT,rocket.z/(float)FRACUNIT,-dy/len*128,dx/len*128,0,hit,&owner)>=.99f)I_Error("Door breached with Breachable doors disabled");}
         puts("PASS 2.0 disabled door options: three actual rockets, 500 percent wall damage, wall breaches on, panel intact and passage blocked");
         I_TestDoorDestructionOptions(0,1);
         if(p_destructibledoors)I_Error("Door breaches enabled third-rocket blowout");
         I_TestDoorDestructionOptions(1,0);
        }
        for(int shot=1;shot<=3;++shot){P_RocketDoorImpact(&rocket,face);
            if(sector->rocketdoorhits!=shot)I_Error("2.0 third-rocket count: shot %d, hits %d",shot,sector->rocketdoorhits);
            if(shot<3&&sector->specialdata)I_Error("Strong metal fixture broke before its third rocket");
        }
        if(!sector->specialdata)I_Error("Third rocket failed to blow out door");
        T_VerticalDoor((vldoor_t*)sector->specialdata);SV_SectorChanged(sector);
        if(sector->ceilingheight-sector->floorheight<56*FRACUNIT)I_Error("Third rocket left blocked passage");
        unsigned char* data=malloc(numsectors+8);int size=P_SaveDoorDamage(data);sector->rocketdoorhits=0;P_LoadDoorDamage(data,size);free(data);
        if(sector->rocketdoorhits!=3)I_Error("Third-rocket blowout lost on reload");
        puts("PASS 2.0 third-rocket blowout: disabled guard, first/second hits, guaranteed third hit, cleared passage, save/load");I_Quit();return;
    }
    if(getenv("DOOM_TEST_BACKGROUND_BLASTS")){
        extern int I_TestBackgroundBlasts(void);
        if(gamestate!=GS_LEVEL||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;
        int result=I_TestBackgroundBlasts();if(!result)return;if(result<0)I_Error("Background destruction integration failed");I_Quit();return;
    }
    if(getenv("DOOM_TEST_DESTRUCTION2")){
        extern int I_TestDestruction2(void);
        if(gamestate!=GS_LEVEL||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;
        int result=I_TestDestruction2();if(!result)return;if(result<0)I_Error("Destruction 2.0 integration failed");I_Quit();return;
    }
    if(getenv("DOOM_TEST_MOVING_DOOR")){
        extern int I_TestMovingDoorDamage(void);
        static int stage,start;static line_t *trigger;
        if(gamestate!=GS_LEVEL||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;
        {extern void I_TestDoorBreachOption(int);I_TestDoorBreachOption(1);}
        const side_door_t *door=SD_Description(26);if(!door)I_Error("Missing moving door 26");
        if(!stage){
            if(getenv("DOOM_TEST_DOOR_BREACH")){
                extern int p_breachdoors;if(!p_breachdoors)I_Error("Door breach fixture option disabled");
                sectors[26].ceilingheight=sectors[26].floorheight;SV_SectorChanged(&sectors[26]);
                float nx=-door->uy,ny=door->ux,span=door->halfDepth+48,hit[6];int owner;
                float z=sectors[26].floorheight/(float)FRACUNIT+36;
                float x=door->x-nx*span,y=door->y-ny*span;
                int found=0;
                for(int u=-24;u<=24&&!found;u+=8)for(int h=20;h<=60;h+=8){
                    x=door->x-nx*span+door->ux*u;y=door->y-ny*span+door->uy*u;z=sectors[26].floorheight/(float)FRACUNIT+h;
                    if(SV_Trace(x,y,z,nx*span*2,ny*span*2,0,hit,&owner)<.99f){found=1;break;}
                }
                if(!found)I_Error("Rocket fixture has no solid door area");
                players[0].cheats|=CF_GODMODE;
                for(int shot=0;shot<8&&SV_Trace(x,y,z,nx*span*2,ny*span*2,0,hit,&owner)<.99f;++shot){
                    mobj_t *rocket=P_SpawnMobj((fixed_t)(x*FRACUNIT),(fixed_t)(y*FRACUNIT),(fixed_t)(z*FRACUNIT),MT_ROCKET);
                    rocket->target=players[0].mo;rocket->momx=(fixed_t)(nx*span*2*FRACUNIT);rocket->momy=(fixed_t)(ny*span*2*FRACUNIT);SV_Missile(rocket);
                    {extern void SV_FinishDestruction(void);SV_FinishDestruction();}
                }
                {extern void SV_FinishDestruction(void);SV_FinishDestruction();}
                if(SV_Trace(x,y,z,nx*span*2,ny*span*2,0,hit,&owner)<.99f)I_Error("Rocket did not penetrate the door backing");
                puts("PASS door rocket breach: enabled option, saved backing penetrated, open physical hitscan path");
            }
            if(!getenv("DOOM_TEST_MOVING_DOOR_SAVED")){
                const line_t *l=&lines[door->face[0]];int side=door->side[0];
                float ax=(side?l->v2:l->v1)->x/(float)FRACUNIT,ay=(side?l->v2:l->v1)->y/(float)FRACUNIT;
                float bx=(side?l->v1:l->v2)->x/(float)FRACUNIT,by=(side?l->v1:l->v2)->y/(float)FRACUNIT;
                float len=hypotf(bx-ax,by-ay),nx=(by-ay)/len,ny=-(bx-ax)/len,hit[6];int owner;
                float x=(ax+bx)*.5f,y=(ay+by)*.5f,z=sectors[26].floorheight/(float)FRACUNIT+40;
                if(SV_Trace(x+nx*24,y+ny*24,z,-nx*48,-ny*48,0,hit,&owner)>=1)I_Error("Moving door test shot missed");
                SV_Impact(hit,owner,4);
            }
            {extern void SV_FinishDestruction(void);SV_FinishDestruction();}
            int result=I_TestMovingDoorDamage();if(!result)return;if(result<0)I_Error("Moving door interpolation failed");
            for(int n=0;n<sectors[26].linecount;++n){line_t *l=sectors[26].lines[n];if(l->backsector==&sectors[26]&&l->special==1){trigger=l;break;}}
            if(!trigger)I_Error("Moving door trigger missing");
            EV_VerticalDoor(trigger,players[0].mo);stage=1;start=gametic;return;
        }
        int captureAfter=getenv("DOOM_TEST_MOVING_DOOR_CAPTURE_TIC")?atoi(getenv("DOOM_TEST_MOVING_DOOR_CAPTURE_TIC")):12;
        if(stage==1&&gametic-start>=captureAfter){I_Render3DScreenshotTo("moving-door.png");stage=2;start=gametic;return;}
        if(stage==2&&gametic-start>=4)I_Quit();return;
    }
    if(getenv("DOOM_TEST_SLIDING_DOORS")){
        extern void I_TestSlidingDoors(int);
        static int phase=0,start=0,index=-1,frames=0;static const side_door_t *door;static line_t *trigger;
        if(gamestate!=GS_LEVEL||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;
        mobj_t *m=players[0].mo;
        if(!phase){
            if(p_sidewaysdoors)I_Error("Sliding doors not off by default");
            int count=0;
            for(int n=0;n<numsectors;++n){const side_door_t *d=SD_Description(n);if(!d)continue;++count;
                if(getenv("DOOM_TEST_SLIDING_SECTOR")&&n!=atoi(getenv("DOOM_TEST_SLIDING_SECTOR")))continue;
                if(index>=0||d->halfWidth<40||d->top-sectors[n].floorheight/(float)FRACUNIT<64)continue;
                for(int l=0;l<sectors[n].linecount;++l){line_t *t=sectors[n].lines[l];if(t->backsector==&sectors[n]&&t->special==1){index=n;door=d;trigger=t;break;}}
            }
            printf("SLIDING catalogue: %d supported doors, selected %d\n",count,index);
            if(index<0)I_Error("No supported manual door in fixture");
            I_TestSlidingDoors(1);SV_Active();
            P_UnsetThingPosition(m);m->x=(fixed_t)((door->x+door->uy*(door->halfDepth+48))*FRACUNIT);m->y=(fixed_t)((door->y-door->ux*(door->halfDepth+48))*FRACUNIT);
            m->z=sectors[index].floorheight;m->momx=m->momy=m->momz=0;P_SetThingPosition(m);m->floorz=m->z;m->ceilingz=m->z+128*FRACUNIT;
            m->angle=R_PointToAngle2(m->x,m->y,(fixed_t)(door->x*FRACUNIT),(fixed_t)(door->y*FRACUNIT));players[0].cheats|=CF_GODMODE;
            start=gametic;phase=1;return;
        }
        if(phase==1&&gametic-start>8){EV_VerticalDoor(trigger,m);phase=2;return;}
        if(phase==2){float floor=sectors[index].floorheight/(float)FRACUNIT;
            float fraction=(sectors[index].ceilingheight/(float)FRACUNIT-floor)/(door->openHeight-floor);
            if(fraction<.6f)return;
            {extern int I_TestSlidingDoorSurfaces(int);if(!I_TestSlidingDoorSurfaces(index))I_Error("Sliding roof or edge-track geometry incorrect");}
            float vx=-door->uy,vy=door->ux,span=door->halfDepth+24,hit[6];int owner;
            if(SV_Trace(door->x-vx*span,door->y-vy*span,floor+60,vx*span*2,vy*span*2,0,hit,&owner)<.99f)I_Error("Upper centre gap blocks hitscan");
            float x=door->x+door->ux*door->halfWidth*.85f,y=door->y+door->uy*door->halfWidth*.85f;
            if(SV_Trace(x-vx*span,y-vy*span,floor+32,vx*span*2,vy*span*2,0,hit,&owner)>.99f)I_Error("Sliding panel leaks hitscan");
            for(int edge=0;edge<2;++edge){float rx=edge?x:door->x,ry=edge?y:door->y;
                mobj_t *rocket=P_SpawnMobj((fixed_t)((rx-vx*span)*FRACUNIT),(fixed_t)((ry-vy*span)*FRACUNIT),(fixed_t)((floor+48)*FRACUNIT),MT_ROCKET);
                rocket->target=m;rocket->momx=(fixed_t)(vx*span*2*FRACUNIT);rocket->momy=(fixed_t)(vy*span*2*FRACUNIT);SV_Missile(rocket);
                if(((rocket->flags&MF_MISSILE)!=0)==(edge!=0))I_Error("Rocket collision does not match sliding panels");P_RemoveMobj(rocket);
            }
            fixed_t f,c;
            if(SV_Position(m,(fixed_t)(x*FRACUNIT),(fixed_t)(y*FRACUNIT),&f,&c)!=0)I_Error("Player fits through solid panel");
            if(!P_TryMove(m,(fixed_t)(door->x*FRACUNIT),(fixed_t)(door->y*FRACUNIT)))I_Error("Native player cannot enter centre gap");
            m->momx=m->momy=m->momz=0;m->floorz=m->z;m->ceilingz=(fixed_t)(door->top*FRACUNIT);
            ((vldoor_t*)sectors[index].specialdata)->direction=-1;phase=3;start=gametic;return;
        }
        if(phase==3){vldoor_t *d=(vldoor_t*)sectors[index].specialdata;
            if(d&&d->direction==1){
                // Move out of the doorway for a readable front-on render.
                P_UnsetThingPosition(m);m->x=(fixed_t)((door->x+door->uy*(door->halfDepth+64))*FRACUNIT);m->y=(fixed_t)((door->y-door->ux*(door->halfDepth+64))*FRACUNIT);P_SetThingPosition(m);
                I_TestSlidingDoors(0);if(SD_Enabled())I_Error("Cannot switch sideways doors off");I_TestSlidingDoors(1);
                puts("PASS sliding doors native: default off, actual manual trigger, centre/edge shots, native movement, blocked close reverses, toggle");I_Render3DScreenshotTo("sliding-half.png");phase=4;return;}
            if(gametic-start>160)I_Error("Closing sliding door did not reverse on player");
        }
        if(phase==4&&++frames>3){I_TestSlidingDoors(0);if(SD_Enabled())I_Error("Cannot switch sideways doors off");
            puts("PASS sliding doors native: default off, actual manual trigger, centre/edge shots, native movement, blocked close reverses, toggle");I_Quit();}
        return;
    }
    if(getenv("DOOM_TEST_SKY_ARTWORK")){
        if(gamestate!=GS_LEVEL||!players[0].mo||gametic<12)return;
        extern void I_TestSkyArtwork(int);
        if(getenv("DOOM_CAPTURE_SKY_ARTWORK")){
            static int frames;
            if(++frames==1)I_TestSkyArtwork(atoi(getenv("DOOM_TEST_SKY_ARTWORK")));
            if(frames==3)I_Render3DScreenshotTo("sky-original.png");
            if(frames>4)I_Quit();return;
        }
        I_TestSkyArtwork(atoi(getenv("DOOM_TEST_SKY_ARTWORK")));I_Quit();return;
    }
    if(getenv("DOOM_TEST_HSV_DITHER")){
        static int frames;
        if(gamestate!=GS_LEVEL||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;
        extern void I_TestHSVDither(int);
        ++frames;
        if(frames==1)I_TestHSVDither(-2);
        if(frames==3)I_Render3DScreenshotTo("hsv-off.png");
        if(frames==4)I_TestHSVDither(13);
        if(frames==6)I_Render3DScreenshotTo("hsv-on.png");
        if(frames>=7&&frames<=19)I_TestHSVDither(frames-7);
        if(frames==20)I_TestHSVDither(14);
        if(frames==21)I_TestHSVDither(15);
        if(frames==22)I_TestHSVDither(-1);
        if(frames==24)I_Render3DScreenshotTo("hsv-restored.png");
        if(frames>25){puts("PASS HSV rendering: live toggle, thirteen patterns, range extremes and disabled restoration");I_Quit();}return;
    }
    if(getenv("DOOM_TEST_TOXIC_WASTE")){
        static int frames,start=-1,phase=0;
        if(gamestate!=GS_LEVEL||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;
        extern void I_TestToxicWasteView(int);
        if(++frames==1){extern int I_TestToxicWaste(float,float,float);mobj_t *p=players[0].mo;unsigned a=p->angle>>ANGLETOFINESHIFT;
            float x=p->x/(float)FRACUNIT+finecosine[a]/(float)FRACUNIT*64,y=p->y/(float)FRACUNIT+finesine[a]/(float)FRACUNIT*64;
            extern void I_TestParticleBounces(void);I_TestParticleBounces();
            if(!I_TestToxicWaste(x,y,p->z/(float)FRACUNIT))I_Error("Toxic barrel fixture failed");start=leveltime;return;}
        if(phase==0&&leveltime>=start+12){I_Render3DScreenshotTo("toxic-spray.png");phase=5;return;}
        if(phase==5&&leveltime>=start+TICRATE){I_TestToxicWasteView(0);phase=6;return;}
        if(phase==6&&leveltime>=start+2*TICRATE){I_Render3DScreenshotTo("toxic-barrel-residue.png");phase=1;return;}
        if(phase==1&&leveltime>=start+2*TICRATE+5){I_TestToxicWasteView(1);phase=7;return;}
        if(phase==7&&leveltime>=start+3*TICRATE){I_Render3DScreenshotTo("toxic-floor-flashlight.png");phase=2;return;}
        if(phase==2&&leveltime>=start+4*TICRATE-4){I_TestToxicWasteView(2);phase=4;return;}
        if(phase==4&&leveltime>=start+4*TICRATE){I_Render3DScreenshotTo("toxic-wall-flashlight.png");phase=3;return;}
        if(phase==3&&leveltime>=start+4*TICRATE+5){I_TestToxicWasteView(3);phase=8;return;}
        if(phase==8&&leveltime>=start+4*TICRATE+10){I_Render3DScreenshotTo("toxic-wall-dry.png");phase=9;return;}
        if(phase==9&&leveltime>=start+5*TICRATE)I_Quit();return;
    }
    if(getenv("DOOM_TEST_CREDITS")){
        static int frames;
        if(gamestate!=GS_LEVEL||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;
        extern void M_StartControlPanel(void),I_TestCredits(void);
        if(++frames==1){M_StartControlPanel();I_TestCredits();I_Render3DSettingsKey(SDL_SCANCODE_F7,0);return;}
        if(frames==4)I_Render3DScreenshotTo("f7-credits.png");
        if(frames==5)I_Render3DSettingsKey(SDL_SCANCODE_PAGEDOWN,0);
        if(frames==7)I_Render3DScreenshotTo("f7-tuin-development.png");
        if(frames==8)I_Render3DSettingsKey(SDL_SCANCODE_RIGHT,0);
        if(frames==10)I_Render3DScreenshotTo("f7-licence.png");
        if(frames>11)I_Quit();return;
    }
    if(getenv("DOOM_TEST_PATCH_NOTES")){
        static int frames;
        if(gamestate!=GS_LEVEL||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;
        extern void M_StartControlPanel(void),I_TestPatchNotes(void);
        if(++frames==1){M_StartControlPanel();I_TestPatchNotes();I_Render3DSettingsKey(SDL_SCANCODE_F6,0);return;}
        if(frames==3)I_Render3DScreenshotTo("f6-patch-notes.png");
        if(frames==4)I_Render3DSettingsKey(SDL_SCANCODE_END,0);
        if(frames==6)I_Render3DScreenshotTo("f6-patch-notes-end.png");
        if(frames>7){I_Render3DSettingsKey(SDL_SCANCODE_ESCAPE,0);I_Quit();}return;
    }
    if(getenv("DOOM_CAPTURE_CHEAT_HEAD")){
        static int frames;
        if(gamestate!=GS_LEVEL||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;
        extern void I_CaptureMenuHeadTime(double);
        extern boolean M_Responder(event_t *);
        if(++frames==1){event_t e={ev_keydown,KEY_F5,0,0};I_CaptureMenuHeadTime(2);M_Responder(&e);return;}
        if(frames==3)I_Render3DScreenshotTo("cheat-head-flight-a.png");
        if(frames==4)I_CaptureMenuHeadTime(14);
        if(frames==6)I_Render3DScreenshotTo("cheat-head-flight-b.png");
        if(frames>7){I_CaptureMenuHeadTime(-1);I_Quit();}return;
    }
    if(getenv("DOOM_TEST_ENGINE_BRAND")){
        static int frames;
        if(gamestate!=GS_LEVEL||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;
        extern void M_StartControlPanel(void);
        extern int Menu_BrandOpen(void),menu_brand_hires;
        if(++frames==1){M_StartControlPanel();return;}
        if(frames==3){
            if(!Menu_BrandOpen()||!menu_brand_hires)I_Error("Tuin Engine menu logo failed to load");
            if(getenv("DOOM_TEST_BASE_MENU")){
                extern int M_MenuLumpNum(char *),Game_FontLump(int);
                const char *names[]={"M_NGAME","M_OPTION","M_LOADG","M_SAVEG","M_DOOM","M_SKULL1"};int overridden=0;
                for(int n=0;n<6;++n){int base=W_CheckBaseNumForName((char*)names[n]);
                    if(base<0||M_MenuLumpNum((char*)names[n])!=base)I_Error("PWAD replaced engine menu artwork: %s",names[n]);
                    if(W_CheckNumForName((char*)names[n])!=base)++overridden;
                }
                if(!overridden||Game_FontLump('A')!=W_CheckBaseNumForName("STCFN065"))I_Error("Base-menu fixture did not exercise a PWAD override");
                if(W_CheckNumForName("MAP01")==W_CheckBaseNumForName("MAP01"))I_Error("Menu compatibility suppressed PWAD maps");
                printf("PASS base menu compatibility: %d add-on menu overrides isolated; font and map precedence preserved\n",overridden);
            }
            puts("PASS Tuin Engine branding: embedded pixel logo on main menu");I_Render3DScreenshotTo("tuin-engine-main-menu.png");
        }
        if(frames>4)I_Quit();return;
    }
    if(getenv("DOOM_TEST_ROCKET_FIRE_VIEW")){
        static int frames;
        if(gamestate!=GS_LEVEL||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;
        extern void I_TestRocketFireView(int);
        if(++frames==1){I_TestRocketFireView(atoi(getenv("DOOM_TEST_ROCKET_FIRE_VIEW")));I_Render3DScreenshotTo("rocket-fire.png");}
        if(frames>2)I_Quit();return;
    }
    if(getenv("DOOM_TEST_BLOOD_STRESS")){
        if(gamestate!=GS_LEVEL||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;
        extern void I_TestBloodStress(void);I_TestBloodStress();
        puts("PASS blood stress: both styles");I_Quit();return;
    }
    if(getenv("DOOM_TEST_IMPACT_DENTS")){
        extern int I_TestImpactDents(int);
        static int staged;
        if(gamestate!=GS_LEVEL||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;
        int view=getenv("DOOM_TEST_IMPACT_DENTS_VIEW")!=NULL;
        if(!staged){if(!I_TestImpactDents(view))return;staged=1;}
        if(!view)I_Quit();return;
    }
    if(getenv("DOOM_TEST_SIGHT_ROUTING")){
        extern int SV_CheckSightRouting(void);
        if(gamestate!=GS_LEVEL||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;
        if(!SV_CheckSightRouting())I_Error("Solid sight routing fixture not ready");I_Quit();return;
    }
#ifdef DOOM_TEST_REAL_STARTUP
    if(getenv("TUIN_TEST_SAFE")){
        if(getenv("TUIN_TEST_SAFE_PLAY")&&gamestate==GS_LEVEL&&players[0].mo){
            extern boolean gamekeydown[];
            extern int key_right,key_fire,key_up;
            static int ammo=-1;
            static angle_t facing;
            static boolean turned;
            player_t *p=&players[0];
            if(ammo<0){
                ammo=p->ammo[am_clip];facing=p->mo->angle;
                p->cheats|=CF_GODMODE;
                R_SetViewSize(11,1);
            }
            if(facing!=p->mo->angle)turned=true;
            gamekeydown[key_up]=leveltime<70;
            gamekeydown[key_fire]=leveltime>=35;
            gamekeydown[key_right]=leveltime>=70;
            if(leveltime>=420&&(!turned||p->ammo[am_clip]>=ammo||!detailshift))
                I_Error("Safe Mode low-detail gameplay did not turn and fire");
        }
        return;
    }
    const char *matrix=getenv("TUIN_TEST_MATRIX");
    if(matrix && (*matrix=='w'||*matrix=='r')){
        static int step,phase;
        extern boolean sendsave;
        extern void M_LoadSelect(int);
        if(gamestate!=GS_LEVEL||!players[0].mo||leveltime<2||gameaction!=ga_nothing||sendsave)return;
        int slot=*matrix=='w'?step:5-step;
        int hp=51+slot+gamemission*7;
        char path[256];G_SlotPath(path,slot);
        if(!phase){
            if(*matrix=='w'){
                if(gamemap!=slot+1)I_Error("Unexpected test map");
                players[0].mo->health=players[0].health=hp;
                char desc[24];sprintf(desc,"TEST %d MAP %d",gamemission,slot+1);
                G_SaveGame(slot,desc);
            }else{
                players[0].health=players[0].mo->health=9;
                M_LoadSelect(slot);
            }
            phase=1;return;
        }
        if(*matrix=='r'&&(gamemap!=slot+1||players[0].health!=hp||players[0].mo->health!=hp))
            I_Error("Wrong map or player state loading %s",path);
        fprintf(stderr,"PASS %c %s map %d health %d\n",*matrix,path,gamemap,players[0].health);
        if(++step==6){I_Quit();return;}
        phase=0;
        if(*matrix=='w')G_DeferedInitNew(sk_medium,1,step+1);
        return;
    }
    if(getenv("TUIN_TEST_PICK_SAVE")){
        static int saved;
        char path[256];
        if(gamestate!=GS_LEVEL||!players[0].mo||leveltime<3)return;
        G_SlotPath(path,5);
        if(!saved){
            players[0].health=players[0].mo->health=73;
            G_SaveGame(5,"Campaign validation");saved=1;return;
        }
        if(saved==1){
            extern boolean sendsave;
            if(sendsave||gameaction==ga_savegame)return;
            players[0].health=players[0].mo->health=42;
            char load[256];G_SlotPath(load,5);
            if(strcmp(load,path))I_Error("Wrong campaign slot");
            saved=2;G_LoadGame(load);return;
        }
        if(gameaction==ga_loadgame)return;
        if(players[0].health!=73||players[0].mo->health!=73)I_Error("Save did not restore health");
        fprintf(stderr,"PASS saved and restored %s\n",path);I_Quit();return;
    }
#endif
    if(getenv("DOOM_TEST_RETRO_HUD_VIEW")){
        /* Stable original pistol and camera; rendercheck owns capture/exit. */
        return;
    }
    if(getenv("DOOM_TEST_RETRO_HUD")){
        extern int I_TestRetroHUD(void);
        if(gamestate!=GS_LEVEL||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;
        if(!I_TestRetroHUD())I_Error("Retro HUD check failed");I_Quit();return;
    }
    if(getenv("DOOM_TEST_HIT_BLOOD_COLOURS")){
        extern int I_TestHitBloodColours(void);
        if(gamestate!=GS_LEVEL||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;
        int result=I_TestHitBloodColours();if(!result)return;
        if(result<0)I_Error("Hit blood colour check failed");I_Quit();return;
    }
    if(getenv("DOOM_TEST_CONTROLLER_GESTURE")){
        if(gamestate!=GS_LEVEL||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;
        extern void I_TestControllerGestureInput(void);
        I_TestControllerGestureInput();
        puts("PASS controller gestures: virtual Xbox LT, trigger release, keyboard mixing, focus loss, LB cycling, remapping, disabled mode, saved binding and Use+LT inspection");
        I_Quit();return;
    }
    // Matched E1M1 renders for the three atmospheric light switches.
    if(getenv("DOOM_TEST_SWITCH_LAB")){
        static int frames;
        static line_t *panel;
        if(gamestate!=GS_LEVEL||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;
        if(++frames==1){
            mobj_t *m=players[0].mo;
            int tested=0;
            for(int i=0;i<numlines;++i){
                line_t *line=&lines[i];
                if(line->special!=138||line->tag!=32000)continue;
                side_t *side=&sides[line->sidenum[0]];
                int before=side->midtexture;
                char name[9];R_TextureName(before,name);
                if(!strcmp(name,"SW1COMP"))panel=line;
                P_UseSpecialLine(m,line,0);
                if(side->midtexture==before)I_Error("Switch %s did not activate",name);
                for(int t=0;t<TICRATE;++t)P_UpdateSpecials();
                if(side->midtexture!=before)I_Error("Switch %s did not reset",name);
                ++tested;
            }
            if(tested!=40||!panel)I_Error("Expected all 40 LiquidLab buttons");
            P_UnsetThingPosition(m);
            m->x=panel->v1->x-96*FRACUNIT;m->y=(panel->v1->y+panel->v2->y)/2;
            P_SetThingPosition(m);m->angle=0;
            m->z=m->floorz=m->subsector->sector->floorheight;
            m->ceilingz=m->subsector->sector->ceilingheight;
            players[0].viewz=m->z+41*FRACUNIT;
        }
        if(frames==4)I_Render3DScreenshotTo("before.png");
        if(frames==7)P_UseSpecialLine(players[0].mo,panel,0);
        if(frames==9)I_Render3DScreenshotTo("after.png");
        if(frames==11||frames==15){
            mobj_t *m=players[0].mo;
            P_UnsetThingPosition(m);
            m->x=-48*FRACUNIT;m->y=(frames==11?5824:6000)*FRACUNIT;
            P_SetThingPosition(m);m->angle=frames==11?ANG180:ANG90;
            m->z=m->floorz=m->subsector->sector->floorheight;
            m->ceilingz=m->subsector->sector->ceilingheight;
            players[0].viewz=m->z+41*FRACUNIT;
        }
        if(frames==13)I_Render3DScreenshotTo("monitor.png");
        if(frames==17)I_Render3DScreenshotTo("gallery.png");
        if(frames==19){printf("PASS 40 LiquidLab switch pairs and monitor views\n");I_Quit();}
        return;
    }
    if(getenv("DOOM_TEST_VOLUME_VIEW")){
        static int frames;
        if(gamestate!=GS_LEVEL||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;
        if(++frames==1){
            int view=atoi(getenv("DOOM_TEST_VOLUME_VIEW"));
            if(numsectors<86||view<0||view>4)I_Error("Expected volume fixture");
            int x[]={1640,704,-500,464,1104},y[]={-2456,-3232,-3380,-608,385};
            mobj_t *m=players[0].mo;
            P_UnsetThingPosition(m);m->x=x[view]*FRACUNIT;m->y=y[view]*FRACUNIT;P_SetThingPosition(m);
            m->z=m->floorz=m->subsector->sector->floorheight;
            m->ceilingz=m->subsector->sector->ceilingheight;
            players[0].viewz=m->z+41*FRACUNIT;
            m->angle=view==2?0:ANG180;
            if(!view){
                int h=getenv("DOOM_TEST_VOLUME_HEIGHT")?atoi(getenv("DOOM_TEST_VOLUME_HEIGHT")):68;
                sectors[26].ceilingheight=h*FRACUNIT;
            }
        }
        if(frames==10)I_Render3DScreenshotTo("volumes.png");
        if(frames>10)I_Quit();
        return;
    }
    if(getenv("DOOM_TEST_LTP")){
        static int frames;
        extern void I_TestLiquidView(const char *);
        if(gamestate!=GS_LEVEL||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;
        if(++frames==1)I_TestLiquidView(getenv("DOOM_TEST_LTP"));
        if(frames==3)I_Render3DScreenshotTo("liquid-test.png");
        if(frames>3)I_Quit();
        return;
    }
    if(getenv("DOOM_TEST_RETRO_SPLAT_VIEW")||getenv("DOOM_TEST_RETRO_WALL")){
        static int frames;
        extern void I_TestRetroBloodView(void);
        extern void I_TestRetroBloodOption(int,int);
        if(gamestate!=GS_LEVEL||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;
        if(++frames==1){
            I_TestRetroBloodOption(1,0);I_TestRetroBloodView();
            if(getenv("DOOM_TEST_SPLAT_CORPSE")){
                mobj_t *p=players[0].mo;
                unsigned a=p->angle>>ANGLETOFINESHIFT;
                mobj_t *g=P_SpawnMobj(p->x+77*finecosine[a],p->y+77*finesine[a],ONFLOORZ,MT_POSSESSED);
                g->health=-100;g->flags=MF_CORPSE;g->height/=4;
                P_SetMobjState(g,S_POSS_XDIE9);
            }
        }
        if(frames==2)I_Render3DScreenshotTo(getenv("DOOM_TEST_RETRO_WALL")?"retro-wall.png":"retro-splat-view.png");
        if(frames>2)I_Quit();return;
    }
    if(getenv("DOOM_TEST_RETRO_BLOOD")){test_retro_blood();return;}
    if(getenv("DOOM_TEST_TIMED_BERSERK")){test_timed_berserk();return;}
#endif
#ifdef DOOM_RENDER3D
    if(getenv("DOOM_TEST_ROMERO_NOTES")){
        static int frames;
        if(gamestate!=GS_LEVEL||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;
        if(++frames==4){extern int I_TestRomeroNotes(void);if(!I_TestRomeroNotes())I_Error("Romero commentary integration regression");puts("PASS Romero integration: 27 original maps, replacement map rejection, persistent deduplication, portrait/typewriter rendering and toggle");I_Render3DScreenshotTo("romero-notes.png");}
        if(frames>8)I_Quit();return;
    }
    if(getenv("DOOM_TEST_SECRET_GROUNDING")){
        if(gamestate!=GS_LEVEL||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;
        player_t *p=&players[0];mobj_t *m=p->mo;int sector=-1;
        for(int i=0;i<numsectors;++i)if(sectors[i].special==9&&SD_Description(i)){sector=i;break;}
        if(sector<0)I_Error("Secret grounding: no secret door fixture");
        sector_t *s=&sectors[sector];const side_door_t *door=SD_Description(sector);
        s->ceilingheight=(fixed_t)(door->openHeight*FRACUNIT);SV_SectorChanged(s);
        P_UnsetThingPosition(m);m->x=(fixed_t)(door->x*FRACUNIT);m->y=(fixed_t)(door->y*FRACUNIT);m->z=s->floorheight;P_SetThingPosition(m);
        if(m->subsector->sector!=s)I_Error("Secret grounding: player outside secret");
        m->floorz=s->floorheight;m->ceilingz=s->ceilingheight;
        fixed_t floor=m->floorz,ceiling=m->ceilingz;int supported=SV_Position(m,m->x,m->y,&floor,&ceiling);
        if(supported==0)I_Error("Secret grounding: player does not fit open door");
        if(supported==1){m->floorz=floor;m->ceilingz=ceiling;m->z=floor;}
        int before=p->secretcount;
        unsigned beforeSound=I_TestSecretSoundRequests();
        printf("Secret grounding: sector %d, floor delta %.6f, collision %d\n",sector,(m->z-s->floorheight)/(double)FRACUNIT,supported);
        P_PlayerInSpecialSector(p);
        if(p->secretcount!=before+1||s->special)I_Error("Grounded secret not credited at actual collision support");
        if(I_TestSecretSoundRequests()!=beforeSound+1)I_Error("Grounded secret did not request its discovery sound");
        if(s->special)P_PlayerInSpecialSector(p);if(p->secretcount!=before+1)I_Error("Secret counted twice");
        if(I_TestSecretSoundRequests()!=beforeSound+1)I_Error("Secret discovery sound repeated");
        s->special=9;m->floorz=s->floorheight+FRACUNIT/100;m->z=m->floorz+FRACUNIT;
        P_PlayerInSpecialSector(p);if(s->special!=9||p->secretcount!=before+1)I_Error("Airborne player awarded secret");
        if(I_TestSecretSoundRequests()!=beforeSound+1)I_Error("Airborne player triggered secret audio");
        m->z=m->floorz;P_PlayerInSpecialSector(p);
        if(s->special||p->secretcount!=before+2)I_Error("Grounded sub-unit support lost secret");
        s->special=9;m->floorz=m->z=s->floorheight+8*FRACUNIT;
        P_PlayerInSpecialSector(p);if(s->special!=9)I_Error("Secret awarded from raised ledge");
        m->floorz=m->z=s->floorheight;P_PlayerInSpecialSector(p);
        if(s->special||p->secretcount!=before+3)I_Error("Exact classic secret floor changed");
        if(I_TestSecretSoundRequests()!=beforeSound+3)I_Error("Secret sound count differs from discoveries");
        puts("PASS secret grounding: actual collision support, sub-unit tolerance, single award, airborne/ledge exclusions and classic floor");I_Quit();return;
    }
    if(getenv("DOOM_TEST_SECRET_SAVED")){
        extern int I_TestSecretSaved(void);
        if(gamestate!=GS_LEVEL||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;
        static int capture;
        if(capture){if(gametic>=capture+4)I_Quit();return;}
        int result=I_TestSecretSaved();if(!result)return;
        if(result<0)I_Error("Saved secret door integration failed");
        I_Render3DScreenshotTo("saved-secret.png");capture=gametic;return;
    }
    if(getenv("DOOM_TEST_SECRET_DISSOLVE")){
        extern int I_TestSecretDissolve(void);
        if(gamestate!=GS_LEVEL||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;
        int result=I_TestSecretDissolve();if(!result)return;
        if(result<0)I_Error("Secret dissolve integration failed");I_Quit();return;
    }
    if(getenv("DOOM_TEST_TELEPORT_PREVIEW")){
        extern int I_TestTeleporterPreview(void);
        if(gamestate!=GS_LEVEL||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;
        int result=I_TestTeleporterPreview();if(!result)return;
        if(result<0)I_Error("Teleporter preview integration failed");I_Quit();return;
    }
    if(getenv("DOOM_TEST_HANDHELD_FLASHLIGHT")){
        extern int I_TestHandheldFlashlight(void);
        if(gamestate!=GS_LEVEL||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;
        if(getenv("DOOM_TEST_BEAM_CAPTURE")){
            extern void I_TestFlashlightAtmosphere(int);
            static int step=0;
            const char *names[]={"flash-clear.png","flash-fog.png","headlamp-fog.png"};
            players[consoleplayer].message=NULL;
            if(step>=9){I_Quit();return;}
            I_TestFlashlightAtmosphere(step/3);
            if(step%3==1)I_Render3DScreenshotTo(names[step/3]);
            step++;return;
        }
        int result=I_TestHandheldFlashlight();if(!result)return;
        if(result<0)I_Error("Handheld flashlight integration failed");I_Quit();return;
    }
    if(getenv("DOOM_TEST_QUAKE_ROCKET")){
        extern int I_TestQuakeRocketImpact(void);
        extern void I_TestIndoorSmokeDefaults(void);
        if(gamestate!=GS_LEVEL||!players[0].mo||(R_RewindReady&&!R_RewindReady()))return;
        int result=I_TestQuakeRocketImpact();if(!result)return;
        I_TestIndoorSmokeDefaults();
        if(result<0)I_Error("Quake rocket explosion integration failed");I_Quit();return;
    }
    if(getenv("DOOM_TEST_GUIDE_HOTKEY")){
        extern void I_TestGuideKeyInput(int,int,int);extern int r_photoactive;extern int I_PhotoKey(int);
        if(gamestate!=GS_LEVEL&&gamestate!=GS_DEMOSCREEN)return;
        if(gamestate==GS_LEVEL&&(!players[0].mo||(R_RewindReady&&!R_RewindReady())))return;
        int wasPaused=paused;
        if(I_Render3DSettingsOpen())I_Error("F1 fixture starts with a panel open");
        I_TestGuideKeyInput(SDL_SCANCODE_F1,1,0);if(!I_Render3DSettingsOpen())I_Error("SDL F1 did not open guide");
        I_TestGuideKeyInput(SDL_SCANCODE_F1,1,1);if(!I_Render3DSettingsOpen())I_Error("Held F1 toggled guide repeatedly");
        I_TestGuideKeyInput(SDL_SCANCODE_F1,0,0);if(!I_Render3DSettingsOpen())I_Error("F1 release closed guide");
        I_TestGuideKeyInput(SDL_SCANCODE_F1,1,0);if(I_Render3DSettingsOpen()||paused!=wasPaused)I_Error("SDL F1 did not close guide safely");
        I_TestGuideKeyInput(SDL_SCANCODE_F1,0,0);
        if(gamestate==GS_LEVEL){
            I_PdaToggle();if(!I_PdaOpen())I_Error("PDA fixture did not open");
            I_TestGuideKeyInput(SDL_SCANCODE_F1,1,0);if(!I_Render3DSettingsOpen()||I_PdaOpen())I_Error("PDA swallowed SDL F1");
            I_TestGuideKeyInput(SDL_SCANCODE_F1,0,0);I_TestGuideKeyInput(SDL_SCANCODE_F1,1,0);I_TestGuideKeyInput(SDL_SCANCODE_F1,0,0);
            I_PhotoKey(SDL_SCANCODE_F8);if(!r_photoactive)I_Error("Photo fixture did not open");
            I_TestGuideKeyInput(SDL_SCANCODE_F1,1,0);if(!I_Render3DSettingsOpen()||r_photoactive)I_Error("Photo mode swallowed SDL F1");
            I_TestGuideKeyInput(SDL_SCANCODE_F1,0,0);I_TestGuideKeyInput(SDL_SCANCODE_F1,1,0);I_TestGuideKeyInput(SDL_SCANCODE_F1,0,0);
        }
        for(int modal=0;modal<3;++modal){
            extern int I_TestGuideModalInput(int);
            I_TestGuideKeyInput(SDL_SCANCODE_F4,1,0);if(!I_Render3DSettingsOpen())I_Error("SDL F4 fixture did not open");
            I_TestGuideKeyInput(SDL_SCANCODE_F4,0,0);
            if(modal&&!I_TestGuideModalInput(modal==2))I_Error("F4 modal fixture did not open");
            I_TestGuideKeyInput(SDL_SCANCODE_F1,1,0);if(!I_Render3DSettingsOpen())I_Error("F1 from F4 did not show guide");
            I_TestGuideKeyInput(SDL_SCANCODE_F1,0,0);I_TestGuideKeyInput(SDL_SCANCODE_F1,1,0);
            if(I_Render3DSettingsOpen())I_Error("F1 from F4 modal %d toggled the wrong panel",modal);
            I_TestGuideKeyInput(SDL_SCANCODE_F1,0,0);
        }
        extern void I_TestGuidePhysicalInput(int);
        I_TestGuidePhysicalInput(1);if(!I_Render3DSettingsOpen())I_Error("Physical F1 fallback did not open guide");
        I_TestGuidePhysicalInput(1);if(!I_Render3DSettingsOpen())I_Error("Physical F1 hold toggled guide twice");
        I_TestGuideKeyInput(SDL_SCANCODE_F1,1,0);if(!I_Render3DSettingsOpen())I_Error("Delayed SDL F1 duplicated physical press");
        I_TestGuideKeyInput(SDL_SCANCODE_F1,0,0);I_TestGuidePhysicalInput(0);
        I_TestGuidePhysicalInput(1);if(I_Render3DSettingsOpen()||paused!=wasPaused)I_Error("Physical F1 fallback did not close safely");
        I_TestGuidePhysicalInput(0);
        puts("PASS SDL guide hotkey: real keyboard routing, repeat/release, pause, PDA/photo and F4 transition");I_Quit();return;
    }
    if(getenv("DOOM_TEST_STARTUP_GUIDE")){
        static int frames;
        if(gamestate!=GS_LEVEL&&gamestate!=GS_DEMOSCREEN)return;
        if(gamestate==GS_LEVEL&&(!players[0].mo||(R_RewindReady&&!R_RewindReady())))return;
        if(++frames==1){const char *preview=getenv("DOOM_CAPTURE_GUIDE");if(preview){extern void I_TestStartupGuidePreview(int);I_TestStartupGuidePreview(atoi(preview));I_Render3DScreenshotTo("startup-guide.png");}
          if(!M_CheckParm("-rendercheck"))I_Render3DScreenshotTo("startup-guide.png");}
        if(frames==4){extern int I_TestStartupGuide(void);if(!I_TestStartupGuide())I_Error("Startup guide controls or persistence regression");puts("PASS startup guide: Lucida Console, every chapter fits, complete settings catalogue, live switches/choices/sliders, disabled controls, key binding, experimental confirmation, descriptions, mouse/keyboard, saved preferences, startup and F4 tools");I_Quit();}return;
    }

    if(getenv("DOOM_TEST_EXISTING_RUN")){test_existing_run();return;}
    if(getenv("DOOM_TEST_RECORDED_MAP_CASE")){test_recorded_map_case();return;}
    if(getenv("DOOM_TEST_BODY_VIEW")){
        static int aimed;
        if(!aimed&&gamestate==GS_LEVEL&&players[0].mo){
            I_Render3DLook(atoi(getenv("DOOM_TEST_BODY_VIEW")));aimed=1;
        }
        return;
    }
    if(getenv("DOOM_TEST_RUN_REPLAY")){test_clean_run();return;}
    if(getenv("DOOM_TEST_RUN_REPLAY_LIVE")){test_clean_run_live();return;}
    if(getenv("DOOM_TEST_REWIND")){test_rewind();return;}
#ifdef DOOM_RENDER3D
    if(getenv("DOOM_TEST_REWIND_LIVE")){test_rewind_live();return;}
#endif
    if(getenv("DOOM_TEST_TIME_CONTROLS")){test_time_controls();return;}
    if(getenv("DOOM_TEST_BUNDLED_ONLY")){
        if(gamestate==GS_LEVEL&&gametic>10){
            test_fluid_monsters();
            extern void I_TestBundledModSettings(void);I_TestBundledModSettings();
            I_Quit();
        }return;
    }

    if(getenv("DOOM_TEST_PLAYER_STUCK")){
        if(gamestate!=GS_LEVEL||!players[0].mo||gametic<2)return;
        mobj_t *m=players[0].mo;extern int p_breakablewalls;
        printf("PLAYER map=%d pos=%.3f %.3f %.3f floor=%.3f ceil=%.3f sector=%d radius=%.1f height=%.1f dig=%d through=%d deep=%d\n",gamemap,m->x/(double)FRACUNIT,m->y/(double)FRACUNIT,m->z/(double)FRACUNIT,m->floorz/(double)FRACUNIT,m->ceilingz/(double)FRACUNIT,(int)(m->subsector->sector-sectors),m->radius/(double)FRACUNIT,m->height/(double)FRACUNIT,p_breakablewalls,p_throughwalls,p_deeperdig);
        for(int off=0;off<2;++off){
            int saved=p_breakablewalls;if(off)p_breakablewalls=0;
            for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx){
                int owner=-1;fixed_t x=m->x+dx*4*FRACUNIT,y=m->y+dy*4*FRACUNIT;
                int dig=P_GlobalDigPosition(m,x,y,&owner),fit=P_CheckPosition(m,x,y);
                printf("PROBE off=%d dir=%d,%d dig=%d owner=%d fit=%d\n",off,dx,dy,dig,owner,fit);
            }p_breakablewalls=saved;
        }
        if(getenv("DOOM_TEST_LEDGE")){
            if(P_TryMove(m,m->x,m->y+4*FRACUNIT))I_Error("Ledge permits deeper wall penetration");
            fixed_t x=m->x,y=m->y;
            for(int n=1;n<=12;++n)if(!P_TryMove(m,x,y-n*4*FRACUNIT))I_Error("Ledge blocks outward retreat at %d",n);
            if(!P_TryMove(m,m->x+4*FRACUNIT,m->y)||!P_TryMove(m,m->x-8*FRACUNIT,m->y))I_Error("Movement remains stuck after retreat");
            puts("Ledge save: deeper penetration rejected; outward retreat and free movement passed.");I_Quit();return;
        }
        fixed_t sx=m->x,sy=m->y;
        for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx){
            if(!P_TryMove(m,sx+dx*4*FRACUNIT,sy+dy*4*FRACUNIT)||!P_TryMove(m,sx,sy))I_Error("Saved player cannot move and return in direction %d,%d",dx,dy);
        }
        puts("Stuck save: all eight directions and return passed with destruction enabled.");
        I_Render3DScreenshotTo("stuck-player.png");I_Quit();return;
    }
    if(getenv("DOOM_TEST_CRUMBLE")){
        if(gamestate!=GS_LEVEL||!players[0].mo||gametic<12)return;
        P_GlobalDigReset();p_throughwalls=1;
        void (*saved)(float,float,float)=R_CraterCrumble;R_CraterCrumble=countCrumble;crumbleEvents=0;
        for(int n=0;n<120;++n)global_hit(2,0,40+(n*17)%56,24+(n*13)%48);
        R_CraterCrumble=saved;
        if(!crumbleEvents)I_Error("No small-remnant crumble events");
        if(P_GlobalDigDepth(2,0,120,112)>0)I_Error("Crumble damaged untouched wall");
        printf("Crumble: %d events; untouched material preserved.\n",crumbleEvents);I_Quit();return;
    }
    if(getenv("DOOM_TEST_SHARED_EDGES")){
        static int capture=0;
        if(gamestate!=GS_LEVEL||!players[0].mo||gametic<12)return;
        if(capture){if(gametic<capture)return;I_Render3DScreenshotTo("shared-edge.png");I_Quit();return;}
        p_throughwalls=1;p_deeperdig=0;P_GlobalDigReset();
        global_hit(1,0,248,48);
        float ca=P_GlobalDigDepth(1,0,256,48),cb=P_GlobalDigDepth(2,0,0,48),cx,cy,dx,dy;
        P_GlobalDigWallPoint(1,0,256,48,ca,&cx,&cy);P_GlobalDigWallPoint(2,0,0,48,cb,&dx,&dy);
        if(ca<=0||fabsf(ca-cb)>.001f||hypotf(cx-dx,cy-dy)>.001f)I_Error("Angled crater join leaves a seam");
        P_GlobalDigReset();global_hit(2,0,120,48);
        float a=P_GlobalDigDepth(2,0,128,48),b=P_GlobalDigDepth(3,0,0,48);
        if(a<=0||fabsf(a-b)>.001f)I_Error("Joined wall depth mismatch: %f %f",a,b);
        float ax,ay,bx,by;P_GlobalDigWallPoint(2,0,128,48,a,&ax,&ay);P_GlobalDigWallPoint(3,0,0,48,b,&bx,&by);
        if(hypotf(ax-bx,ay-by)>.001f)I_Error("Joined wall vertex mismatch");
        for(int n=0;n<40;++n)for(int u=96;u<=160;u+=16)for(int z=0;z<=80;z+=16)global_hit(u<128?2:3,0,u<128?u:u-128,z);
        if(P_GlobalDigBreachMargin(2,0,128,32)<=0||P_GlobalDigBreachMargin(3,0,0,32)<=0)I_Error("Breach retained split wall post");
        if(!P_GlobalDigBreachRay(2,256,128,32,1,0,0)||!P_GlobalDigBreachRay(5,320,128,32,-1,0,0))I_Error("Split wall blocks shot");
        mobj_t *m=players[0].mo;
        P_UnsetThingPosition(m);m->x=232*FRACUNIT;m->y=128*FRACUNIT;m->z=0;P_SetThingPosition(m);m->floorz=0;m->ceilingz=128*FRACUNIT;
        for(int x=232;x<=344;x+=2)if(!P_TryMove(m,x*FRACUNIT,128*FRACUNIT))I_Error("Split wall blocks body at %d",x);
        for(int x=344;x>=232;x-=2)if(!P_TryMove(m,x*FRACUNIT,128*FRACUNIT))I_Error("Split wall blocks reverse body at %d",x);
        m->angle=0;players[0].viewz=41*FRACUNIT;I_Render3DScreenshotTo("shared-edge.png");
        puts("Shared wall edges: angled and coplanar mesh vertices, removed seam, shots and two-way walking passed.");capture=gametic+4;return;
    }
    if(getenv("DOOM_TEST_SAVE5")){
        static int capture;
        if(gamestate!=GS_LEVEL||!players[0].mo||gametic<12)return;
        if(capture){if(gametic<capture)return;if(capture>0){I_Render3DScreenshotTo("save5-passage.png");capture=-1;return;}I_Quit();return;}
        mobj_t *m=players[0].mo;fixed_t sx=m->x,sy=m->y,sz=m->z;
        if(gameepisode!=2||gamemap!=1)I_Error("Wrong save 5 fixture");
        for(int y=(int)(sy/FRACUNIT);y>=-1240;y-=2){
            if(!P_TryMove(m,sx,y*FRACUNIT))I_Error("Save 5 passage blocked at %d",y);
            m->z=m->floorz;
        }
        for(int y=-1240;y<=(int)(sy/FRACUNIT);y+=2){
            if(!P_TryMove(m,sx,y*FRACUNIT))I_Error("Save 5 reverse passage blocked at %d",y);
            m->z=m->floorz;
        }
        if(!P_TryMove(m,sx,sy))I_Error("Save 5 return blocked");
        m->z=sz;players[0].viewz=sz+VIEWHEIGHT;
        puts("Save 5: existing damage permits two-way walking without adding impacts.");
        capture=gametic+4;return;
    }
    if(getenv("DOOM_TEST_CHAINGUN_BOOST")){
        extern int p_boostchaingun,p_fluidweapons;
        if(gamestate!=GS_LEVEL||!players[0].mo||gametic<12)return;
        player_t *p=&players[0];p->readyweapon=wp_chaingun;
        p_boostchaingun=1;p->backpack=0;P_UpdateChaingunAmmo(p);
        if(p->maxammo[am_clip]!=200)I_Error("Unbackpacked bullet cap changed");
        p->backpack=1;P_UpdateChaingunAmmo(p);
        if(p->maxammo[am_clip]!=600)I_Error("Boosted backpack cap not 600");
        for(int fluid=0;fluid<2;++fluid)for(int boost=0;boost<2;++boost){
            p_fluidweapons=fluid;p_boostchaingun=boost;p->ammo[am_clip]=200;int tics=0;
            for(int n=0;n<6;++n){p->refire=n/2;P_SetPsprite(p,ps_weapon,(n%2)?S_CHAIN2:S_CHAIN1);tics+=p->psprites[ps_weapon].tics;}
            if(tics!=(boost?16:24)||p->ammo[am_clip]!=194)I_Error("Chaingun rate/ammo failed fluid %d boost %d ticks %d",fluid,boost,tics);
        }
        p_boostchaingun=0;p->ammo[am_clip]=550;P_UpdateChaingunAmmo(p);
        if(p->maxammo[am_clip]!=400||p->ammo[am_clip]!=400)I_Error("Normal backpack cap not restored");
        puts("PASS chaingun 50 percent cadence, six bullets for six shots, classic/Fluid, 200/600/400 caps");I_Quit();return;
    }
    if(getenv("DOOM_TEST_ARENA_TIMEOUT")){
        if(gamestate!=GS_LEVEL||!players[0].mo||gametic<12)return;
        float x,y,r;int left,normal=0,alive=0,total=totalkills;
        if(!P_ArenaView(&x,&y,&r,&left))I_Error("Timeout fixture not active");
        for(thinker_t *th=thinkercap.next;th!=&thinkercap;th=th->next)if(th->function.acp1==(actionf_p1)P_MobjThinker){
            mobj_t *m=(mobj_t*)th;if(m->flags&MF_COUNTKILL){if(!(m->flags&MF_ARENA))normal++;else if(m->health>0)alive++;}
        }
        int size=P_ArenaSave(NULL),elapsed;unsigned char *data=malloc(size);P_ArenaSave(data);memcpy(&elapsed,data+size-4,4);
        if(!alive)I_Error("Timeout fixture has no arena monsters");
        arena_original_sound=R_ArenaAnnouncement;R_ArenaAnnouncement=arena_test_sound;
        int ticks=120*TICRATE-elapsed;
        for(int n=0;n<ticks-1;++n){
            P_ArenaTick();
            if(!P_ArenaView(&x,&y,&r,&left))I_Error("Arena timeout released too early");
            if(n==ticks/2){P_ArenaSave(data);if(P_ArenaLoad(data,size)!=size)I_Error("Timer save/load rejected");}
        }
        P_ArenaTick();free(data);
        if(P_ArenaView(&x,&y,&r,&left))I_Error("Arena did not time out at two minutes");
        int after=0;
        for(thinker_t *th=thinkercap.next;th!=&thinkercap;th=th->next)if(th->function.acp1==(actionf_p1)P_MobjThinker){
            mobj_t *m=(mobj_t*)th;if(m->flags&MF_ARENA)I_Error("Timeout left arena monster");if(m->flags&MF_COUNTKILL)after++;
        }
        if(after!=normal||totalkills!=total-alive)I_Error("Timeout changed original monsters or kill total");
        P_ArenaTick();if(P_ArenaView(&x,&y,&r,&left)||arena_safe_calls!=1)I_Error("Timeout relocked or repeated audio");
        puts("PASS two-minute timeout, persisted timer, encounter-only cleanup, kill totals and one safe announcement");I_Quit();return;
    }
    if(getenv("DOOM_TEST_LOCKDOWN_STUCK")){
        static int start=-1;static mobj_t *imp;static fixed_t x,y;static int moved;
        if(gamestate!=GS_LEVEL||!players[0].mo||gametic<12)return;
        if(start<0){
            start=gametic;players[0].cheats|=CF_GODMODE;fixed_t nearest=0x7fffffff;
            for(thinker_t *th=thinkercap.next;th!=&thinkercap;th=th->next)if(th->function.acp1==(actionf_p1)P_MobjThinker){
                mobj_t *m=(mobj_t*)th;if(m->type!=MT_TROOP||m->health<=0)continue;
                fixed_t d=P_AproxDistance(m->x-players[0].mo->x,m->y-players[0].mo->y);
                if(d<nearest){nearest=d;imp=m;}
            }
            if(!imp)I_Error("Stuck fixture has no imp");x=imp->x;y=imp->y;
            {extern fixed_t tmdropoffz;int fits=P_CheckPosition(imp,imp->x,imp->y);
             printf("Imp footprint fits %d floor %d dropoff %d ceiling %d radius %d\n",fits,tmfloorz/FRACUNIT,tmdropoffz/FRACUNIT,tmceilingz/FRACUNIT,imp->radius/FRACUNIT);}

            printf("Stuck imp at %d,%d z %d flags %x arena %d\n",x/FRACUNIT,y/FRACUNIT,imp->z/FRACUNIT,imp->flags,P_ArenaWave());fflush(stdout);
        }
        if(P_AproxDistance(imp->x-x,imp->y-y)>32*FRACUNIT)moved=1;
        if(gametic-start>25*TICRATE){
            printf("Imp now %d,%d z %d moved %d\n",imp->x/FRACUNIT,imp->y/FRACUNIT,imp->z/FRACUNIT,moved);
            if(!moved)I_Error("Saved ledge imp failed to recover");
            puts("PASS saved lockdown imp escapes ledge");I_Quit();
        }return;
    }
    if(getenv("DOOM_TEST_ARENA_CRASH")){
        static int start=-1;
        if(gamestate!=GS_LEVEL||!players[0].mo||gametic<12)return;
        if(start<0){
            start=gametic;p_keyarena=1;players[0].cheats|=CF_GODMODE;
            players[0].cards[it_yellowcard]=0;P_GiveCard(&players[0],it_yellowcard);
            puts("CRASH fixture: yellow key arena triggered");fflush(stdout);
        }
        if(gametic-start==2){
            extern int numspechit;extern boolean floatok;
            float x,y,r;int left;
            if(!P_ArenaView(&x,&y,&r,&left))I_Error("Saved fixture did not start arena");
            numspechit=-1;floatok=true;
            if(P_TryMove(players[0].mo,(fixed_t)((x+r+128)*FRACUNIT),(fixed_t)(y*FRACUNIT))||numspechit!=0||floatok)
                I_Error("Arena block retained stale collision state");
            puts("PASS arena block clears consumed special-line and float state");
        }
        if(gametic-start>350){
            int spawned=0;
            for(thinker_t *th=thinkercap.next;th!=&thinkercap;th=th->next)
                if(th->function.acp1==(actionf_p1)P_MobjThinker&&(((mobj_t*)th)->flags&MF_ARENA))spawned++;
            if(!spawned)I_Error("Saved arena fixture did not spawn any monsters");
            printf("PASS saved yellow-key arena survives announcement and spawning (%d monsters)\n",spawned);I_Quit();
        }
        return;
    }
    if(getenv("DOOM_TEST_KEY_ARENA")){
        static int stage=0,start=0,unsafe=0,waves=0;static unsigned savedserial;static fixed_t sx,sy,sz;
        player_t *p=&players[0];mobj_t *m=p->mo;float ax,ay,ar;int remaining;
        if(gamestate!=GS_LEVEL||!m||gametic<12)return;
        if(!stage){
            thinker_t *th;int oldtime=leveltime;
            arena_original_sound=R_ArenaAnnouncement;R_ArenaAnnouncement=arena_test_sound;
            sx=m->x;sy=m->y;sz=m->z;p_keyarena=1;p_arenaradius=512;P_ArenaTick();
            for(th=thinkercap.next;th!=&thinkercap;th=th->next)if(th->function.acp1==(actionf_p1)P_MobjThinker){mobj_t *q=(mobj_t*)th;if(q!=m&&(q->flags&MF_COUNTKILL))P_RemoveMobj(q);}
            for(int x=-384;x<=384;x+=48)for(int y=-384;y<=384;y+=48){
                fixed_t nx=sx+x*FRACUNIT,ny=sy+y*FRACUNIT;
                if(!P_CheckPosition(m,nx,ny)||tmceilingz-tmfloorz<m->height||abs(tmfloorz-sz)>24*FRACUNIT)continue;
                P_UnsetThingPosition(m);m->x=nx;m->y=ny;m->z=tmfloorz;P_SetThingPosition(m);leveltime+=4;leveltime&=~3;P_ArenaTick();
            }
            P_UnsetThingPosition(m);m->x=sx;m->y=sy;m->z=sz;P_SetThingPosition(m);leveltime=oldtime;
            p->cheats|=CF_GODMODE;p->ammo[am_clip]=200;p->cards[it_redcard]=0;P_GiveCard(p,it_redcard);P_GiveCard(p,it_redcard);stage=1;start=gametic;
        }
        if(stage==1&&P_ArenaView(&ax,&ay,&ar,&remaining)){
            int bytes=P_ArenaSave(NULL);unsigned char *data=malloc(bytes);
            if(remaining<7||remaining>25)I_Error("Arena wave count out of range");
            if(ar!=768)I_Error("Arena radius not increased 50 percent");
            if(!P_ArenaBlocks(m,(fixed_t)((ax+ar+64)*FRACUNIT),(fixed_t)(ay*FRACUNIT)))I_Error("Arena boundary allows escape");
            P_ArenaSave(data);if(P_ArenaLoad(data,bytes)!=bytes)I_Error("Arena save rejected");free(data);
            puts("PASS arena starts with 7-25 planned, boundary blocks, active state saves/loads");
            I_Render3DScreenshotTo("key-arena.png");unsafe=1;stage=3;
            G_SaveGame(7,"Arena validation");{extern void G_DoSaveGame(void);extern boolean sendsave;sendsave=false;G_DoSaveGame();}
            savedserial=r_levelserial;G_LoadGame("doomsav7.dsg");return;
        }
        if(stage==3&&r_levelserial!=savedserial){
            if(!P_ArenaView(&ax,&ay,&ar,&remaining))I_Error("Full save/load lost active arena");
            puts("PASS full native save/load preserves arena wave and barrier");stage=2;
        }
        if(P_ArenaWave())waves|=1<<(P_ArenaWave()-1);
        if(stage==2&&gametic-start<140){
            for(thinker_t *th=thinkercap.next;th!=&thinkercap;th=th->next)if(th->function.acp1==(actionf_p1)P_MobjThinker&&(((mobj_t*)th)->flags&MF_ARENA))I_Error("Arena spawned before announcement finished");
        }
        if(stage==2&&gametic-start>250){
            for(thinker_t *th=thinkercap.next;th!=&thinkercap;th=th->next)if(th->function.acp1==(actionf_p1)P_MobjThinker){mobj_t *q=(mobj_t*)th;if(q->flags&MF_ARENA)q->health=0;}
            P_ArenaTick();if(!P_ArenaView(&ax,&ay,&ar,&remaining)){
                if(P_ArenaBlocks(m,m->x+1024*FRACUNIT,m->y))I_Error("Cleared arena still blocks");
                if(waves!=7)I_Error("Did not run all three waves: %d",waves);
                if(arena_unsafe_calls!=1||arena_safe_calls!=1)I_Error("Arena announcements %d/%d",arena_unsafe_calls,arena_safe_calls);
                puts("PASS three waves, full announcement lead-in, boundary release, unsafe/safe announcements exactly once");I_Quit();
            }
        }
        if(gametic-start>1200)I_Error("Arena failed to start or finish, active %d",unsafe);
        return;
    }
    if(getenv("DOOM_TEST_SPRITE_FLINCH_GROUNDING")){
        if(gamestate!=GS_LEVEL||!players[0].mo||gametic<12)return;
        extern void I_TestSpriteFlinchGrounding(void);
        I_TestSpriteFlinchGrounding();I_Quit();return;
    }
    if(getenv("DOOM_TEST_KEYED_SHIELDS")){
        if(gamestate!=GS_LEVEL||!players[0].mo||gametic<12)return;
        extern void I_TestKeyedDoorShields(void);
        I_TestKeyedDoorShields();I_Quit();return;
    }
    if(getenv("DOOM_TEST_RED_SHIELD")){
        static int start=-1;
        if(gamestate!=GS_LEVEL||!players[0].mo||gametic<12)return;
        if(start<0){
            line_t *l=&lines[527];mobj_t rocket;int before;unsigned char *oldsolid,*newsolid;
            if(gameepisode!=1||gamemap!=2)I_Error("Wrong reddoor fixture");
            printf("REDDOOR special %d back %d\n",l->special,(int)(l->backsector-sectors));
            memset(&rocket,0,sizeof(rocket));rocket.type=MT_ROCKET;rocket.flags=MF_MISSILE;
            rocket.target=players[0].mo;rocket.height=8*FRACUNIT;rocket.radius=11*FRACUNIT;
            rocket.x=(l->v1->x+l->v2->x)/2;rocket.y=(l->v1->y+l->v2->y)/2;
            rocket.z=48*FRACUNIT;rocket.subsector=R_PointInSubsector(rocket.x,rocket.y);
            p_keydoorshield=1;p_switchdoorshield=0;p_destructibledoors=0;before=SV_SaveSize();oldsolid=malloc(before);newsolid=malloc(before);SV_Save(oldsolid);
            SV_Blast(&rocket,128);
            if(SV_SaveSize()!=before)I_Error("Shield blast changed solid geometry");
            SV_Save(newsolid);if(memcmp(oldsolid,newsolid,before))I_Error("Shield changed saved geometry bytes");free(oldsolid);free(newsolid);
            if(!P_DoorShieldImpact(l->backsector-sectors,rocket.x,rocket.y,rocket.z))I_Error("Saved red door not protected");
            {
                float dx=l->dx/(float)FRACUNIT,dy=l->dy/(float)FRACUNIT,len=sqrtf(dx*dx+dy*dy);
                fixed_t x=rocket.x+(fixed_t)(dy/len*32*FRACUNIT),y=rocket.y-(fixed_t)(dx/len*32*FRACUNIT);
                if(!P_DoorShieldNearby(x,y,rocket.z))I_Error("Red door frame margin unprotected");
                {
                    int special=l->special;
                    const int locks[]={26,27,28,32,33,34};
                    fixed_t edgeX=l->v2->x+(fixed_t)(dx/len*110*FRACUNIT);
                    fixed_t edgeY=l->v2->y+(fixed_t)(dy/len*110*FRACUNIT);
                    float point[6]={edgeX/(float)FRACUNIT,edgeY/(float)FRACUNIT,48,dy/len,-dx/len,0};
                    for(int k=0;k<6;++k){l->special=locks[k];
                        if(!P_DoorShieldNearby(edgeX,edgeY,rocket.z))I_Error("Lock frame type %d unprotected",locks[k]);
                    }
                    l->special=special;
                    before=SV_SaveSize();oldsolid=malloc(before);newsolid=malloc(before);SV_Save(oldsolid);
                    SV_Impact(point,-1,32);
                    // Centre beyond the band, but the crater overlaps its edge.
                    point[0]+=dx/len*70;point[1]+=dy/len*70;
                    SV_Impact(point,-1,64);
                    if(SV_SaveSize()!=before)I_Error("Adjacent wall cut bypassed shield");
                    SV_Save(newsolid);if(memcmp(oldsolid,newsolid,before))I_Error("Adjacent wall geometry changed");
                    free(oldsolid);free(newsolid);
                }
                p_keydoorshield=0;
                if(P_DoorShieldNearby(x,y,rocket.z)||P_DoorShieldImpact(l->backsector-sectors,rocket.x,rocket.y,rocket.z))I_Error("Disabled red shield still active");
                SV_Blast(&rocket,128);
                if(SV_SaveSize()==before)I_Error("Unshielded blast control did not excavate");
                p_keydoorshield=1;
            }
            puts("PASS saved red door rejects blast excavation with blowout off; frame margin protected; toggle off permits damage");start=gametic;
        }
        if(gametic==start+3)I_Render3DScreenshotTo("reddoor-shield.png");
        if(gametic>start+5)I_Quit();return;
    }
    if(getenv("DOOM_TEST_DOOR_SAVE")){
        if(gamestate!=GS_LEVEL||!players[0].mo||gametic<2)return;
        mobj_t *m=players[0].mo;double angle=m->angle*(6.283185307179586/4294967296.0),vx=cos(angle),vy=sin(angle),x=m->x/(double)FRACUNIT,y=m->y/(double)FRACUNIT;
        printf("DOORPLAYER episode=%d map=%d pos=%.1f %.1f %.1f angle=%.2f breach=%d\n",gameepisode,gamemap,x,y,m->z/(double)FRACUNIT,angle,p_breachdoors);
        for(int i=0;i<numlines;++i){line_t *l=&lines[i];double ax=l->v1->x/(double)FRACUNIT,ay=l->v1->y/(double)FRACUNIT,dx=l->dx/(double)FRACUNIT,dy=l->dy/(double)FRACUNIT,det=vx*dy-vy*dx;
            if(fabs(det)<.001)continue;
            double t=((ax-x)*dy-(ay-y)*dx)/det,u=((ax-x)*vy-(ay-y)*vx)/det;
            if(t<0||t>512||u<0||u>1)continue;
            printf("DOORLINE id=%d dist=%.1f u=%.1f front=%d back=%d heights=%.1f/%.1f %.1f/%.1f limit=%.1f margin=%.1f\n",i,t,u*hypot(dx,dy),l->frontsector?(int)(l->frontsector-sectors):-1,l->backsector?(int)(l->backsector-sectors):-1,l->frontsector?l->frontsector->floorheight/(double)FRACUNIT:0,l->frontsector?l->frontsector->ceilingheight/(double)FRACUNIT:0,l->backsector?l->backsector->floorheight/(double)FRACUNIT:0,l->backsector?l->backsector->ceilingheight/(double)FRACUNIT:0,P_GlobalDigBreachLimit(i,0,u*hypot(dx,dy),m->z/(float)FRACUNIT+32),P_GlobalDigBreachMargin(i,0,u*hypot(dx,dy),m->z/(float)FRACUNIT+32));
        }
        if(getenv("DOOM_TEST_DOOR_REPAIR")){
            extern fixed_t tmdropoffz;
            // Isolate geometry from the live monster waiting beyond the saved door.
            for(thinker_t *th=thinkercap.next,*next;th!=&thinkercap;th=next){
                next=th->next;if(th->function.acp1!=(actionf_p1)P_MobjThinker)continue;
                mobj_t *q=(mobj_t*)th;if(q!=m&&(q->flags&MF_COUNTKILL))P_RemoveMobj(q);
            }
            if(gameepisode!=3||gamemap!=1)I_Error("Wrong door fixture");
            for(int n=0;n<32;++n)for(int u=32;u<=96;u+=16)for(int h=0;h<=64;h+=16)global_hit(91,0,u,h);
            if(!P_GlobalDigBreachRay(91,448,64,32,0,1,0))I_Error("Floor-backed door still blocks breach ray");
            P_UnsetThingPosition(m);m->x=448*FRACUNIT;m->y=40*FRACUNIT;m->z=0;P_SetThingPosition(m);
            m->floorz=0;m->ceilingz=128*FRACUNIT;
            for(int y=40;y<=120;y+=2)if(!P_TryMove(m,448*FRACUNIT,y*FRACUNIT))I_Error("Floor-backed door blocks walking at %d floor %.1f ceil %.1f drop %.1f",y,tmfloorz/(double)FRACUNIT,tmceilingz/(double)FRACUNIT,tmdropoffz/(double)FRACUNIT);
            for(int y=120;y>=40;y-=2)if(!P_TryMove(m,448*FRACUNIT,y*FRACUNIT))I_Error("Floor-backed door blocks reverse walking at %d",y);
            puts("Saved floor-backed door: impact excavation, breach ray and two-way player passage passed.");
        }
        I_Render3DScreenshotTo("door-save.png");I_Quit();return;
    }
    if(getenv("DOOM_TEST_SOLID_PASSAGE")){
        static int capture,photographed;
        if(gamestate!=GS_LEVEL||!players[0].mo||gametic<12)return;
        if(capture){
            if(gametic>=capture&&!photographed){I_Render3DScreenshotTo("solid-map-passage.png");photographed=1;}
            if(gametic>capture+3)I_Quit();
            return;
        }
        if(!SV_MapMode())I_Error("Ordinary map mode required");
        p_throughwalls=p_breachdoors=1;p_wall_damage=100;
        float hit[6];int owner;
        if(SV_Trace(232,128,40,112,0,0,hit,&owner)>=1)I_Error("Fixture wall starts open");
        for(int x=256;x<=320;x+=16){
            float point[6]={(float)x,128,40,-1,0,0};
            SV_Impact(point,0,44);
        }
        if(SV_Trace(232,128,40,112,0,0,hit,&owner)<1||
           SV_Trace(344,128,40,-112,0,0,hit,&owner)<1)I_Error("Shared map wall still blocks shots");
        mobj_t* m=players[0].mo;
        P_UnsetThingPosition(m);m->x=232*FRACUNIT;m->y=128*FRACUNIT;m->z=FRACUNIT;
        P_SetThingPosition(m);m->floorz=0;m->ceilingz=128*FRACUNIT;
        for(int x=232;x<=344;x+=2)if(!P_TryMove(m,x*FRACUNIT,128*FRACUNIT))I_Error("Shared map volume blocks body at %d",x);
        for(int x=344;x>=232;x-=2)if(!P_TryMove(m,x*FRACUNIT,128*FRACUNIT))I_Error("Shared map volume blocks reverse body at %d",x);
        m->angle=0;players[0].viewz=41*FRACUNIT;
        puts("PASS ordinary map: split linedef destruction, bidirectional shots and native player walking.");
        capture=gametic+4;return;
    }
    if(getenv("DOOM_TEST_STUCKSPIDER")){
        static int loaded=0,start=-1,last=-1;
        static mobj_t *trapped=NULL;static fixed_t originalX,originalY;
        if(!loaded){G_LoadGame(getenv("DOOM_TEST_STUCKSPIDER"));loaded=1;return;}
        if(gameaction!=ga_nothing||gamestate!=GS_LEVEL||!players[0].mo)return;
        if(start<0){start=gametic;players[0].cheats|=CF_GODMODE;
            p_fluidmonsters=M_CheckParm("-fluidmonsters")!=0;
            printf("Spider regression Fluid movement: %d\n",P_FluidEnabled()!=0);
        }
        int elapsed=gametic-start;
        if(last!=elapsed&&elapsed%35==0){last=elapsed;
            for(thinker_t *th=thinkercap.next;th!=&thinkercap;th=th->next){
                if(th->function.acp1!=(actionf_p1)P_MobjThinker)continue;
                mobj_t *m=(mobj_t*)th;
                if((m->type!=MT_SPIDER&&m->type!=MT_BABY)||m->health<=0)continue;
                if(elapsed==0&&m->target){
                    trapped=m;originalX=m->x;originalY=m->y;
                    fixed_t oldz=m->z;m->z=m->floorz;
                    if(P_TryMove(m,m->x-12*FRACUNIT,m->y))I_Error("Spider can approach embedded tall ledge");
                    if(P_TryMove(m,2420*FRACUNIT,m->y))I_Error("Spider can cross tall ledge");
                    extern fixed_t tmfloorz;
                    if(!P_CheckPosition(m,m->x+12*FRACUNIT,m->y)||tmfloorz!=m->floorz)
                        I_Error("Spider cannot retreat along lower floor");
                    m->z=oldz;
                }
                printf("SPIDER %d type %d xyz %.2f %.2f %.2f floor %.2f ceiling %.2f sector %d radius %.1f target %d state %d\n",elapsed,m->type,m->x/(double)FRACUNIT,m->y/(double)FRACUNIT,m->z/(double)FRACUNIT,m->floorz/(double)FRACUNIT,m->ceilingz/(double)FRACUNIT,(int)(m->subsector->sector-sectors),m->radius/(double)FRACUNIT,m->target!=NULL,(int)(m->state-states));
                if(elapsed==0){extern fixed_t tmfloorz,tmceilingz,tmdropoffz;
                    fixed_t box[4]={m->y+m->radius,m->y-m->radius,m->x-m->radius,m->x+m->radius};
                    for(int li=0;li<numlines;++li){line_t *l=&lines[li];
                        if(box[BOXRIGHT]<=l->bbox[BOXLEFT]||box[BOXLEFT]>=l->bbox[BOXRIGHT]||box[BOXTOP]<=l->bbox[BOXBOTTOM]||box[BOXBOTTOM]>=l->bbox[BOXTOP]||P_BoxOnLineSide(box,l)!=-1)continue;
                        printf("LINE %d (%.1f %.1f)-(%.1f %.1f) front %d %.1f back %d %.1f side %d\n",li,l->v1->x/(double)FRACUNIT,l->v1->y/(double)FRACUNIT,l->v2->x/(double)FRACUNIT,l->v2->y/(double)FRACUNIT,(int)(l->frontsector-sectors),l->frontsector->floorheight/(double)FRACUNIT,l->backsector?(int)(l->backsector-sectors):-1,l->backsector?l->backsector->floorheight/(double)FRACUNIT:0,P_PointOnLineSide(m->x,m->y,l));
                    }
                    for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx){
                        fixed_t f=0,c=0;int sv=SV_Position(m,m->x+dx*12*FRACUNIT,m->y+dy*12*FRACUNIT,&f,&c);
                        int ok=P_CheckPosition(m,m->x+dx*12*FRACUNIT,m->y+dy*12*FRACUNIT);
                        printf("PROBE %d %d clear %d sv %d floor %.1f ceiling %.1f drop %.1f\n",dx,dy,ok,sv,tmfloorz/(double)FRACUNIT,tmceilingz/(double)FRACUNIT,tmdropoffz/(double)FRACUNIT);
                    }
                }
            }
        }
        if(elapsed==5)I_Render3DScreenshotTo("stuckspider-before.png");
        if(elapsed>=140){
            if(!trapped||P_AproxDistance(trapped->x-originalX,trapped->y-originalY)<64*FRACUNIT)
                I_Error("Saved spider remained trapped beside tiered ledge");
            if(trapped->z!=-64*FRACUNIT||trapped->x<originalX)
                I_Error("Spider escaped through ledge or onto upper floor");
            puts("PASS saved spider retreats from tiered ledges; approach and crossing blocked");
            I_Render3DScreenshotTo("stuckspider-after.png");I_Quit();}return;
    }
    if(getenv("DOOM_TEST_STUCKBARON")){
        static int start=-1,last=-1;static mobj_t *trapped=NULL;
        static fixed_t originalX,originalY;
        if(gamestate!=GS_LEVEL||!players[0].mo)return;
        if(start<0){start=gametic;players[0].cheats|=CF_GODMODE;}
        int elapsed=gametic-start;
        if(last!=elapsed&&elapsed%35==0){last=elapsed;
            for(thinker_t *th=thinkercap.next;th!=&thinkercap;th=th->next){
                if(th->function.acp1!=(actionf_p1)P_MobjThinker)continue;
                mobj_t *m=(mobj_t*)th;
                if(m->type!=MT_BRUISER||m->health<=0)continue;
                if(elapsed==0&&m->target&&m->ceilingz-m->floorz<m->height+FRACUNIT){
                    trapped=m;originalX=m->x;originalY=m->y;
                }
                printf("BARON %d xyz %.2f %.2f %.2f floor %.2f ceiling %.2f state %d target %d move %d radius %.1f\n",elapsed,m->x/(float)FRACUNIT,m->y/(float)FRACUNIT,m->z/(float)FRACUNIT,m->floorz/(float)FRACUNIT,m->ceilingz/(float)FRACUNIT,(int)(m->state-states),m->target!=NULL,m->movedir,m->radius/(float)FRACUNIT);
                if(elapsed==0){extern fixed_t tmfloorz,tmceilingz,tmdropoffz;
                    for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx){
                        int ok=P_CheckPosition(m,m->x+dx*8*FRACUNIT,m->y+dy*8*FRACUNIT);
                        printf("PROBE %d %d clear %d floor %.1f ceiling %.1f drop %.1f\n",dx,dy,ok,tmfloorz/(float)FRACUNIT,tmceilingz/(float)FRACUNIT,tmdropoffz/(float)FRACUNIT);
                    }
                }
            }
        }
        if(elapsed==10)I_Render3DScreenshotTo("stuckbaron-before.png");
        if(elapsed>=350){
            if(!trapped||P_AproxDistance(trapped->x-originalX,trapped->y-originalY)<64*FRACUNIT)
                I_Error("Saved Baron remained trapped in shallow crater under low ceiling");
            if(trapped->z+trapped->height>trapped->ceilingz+FRACUNIT)
                I_Error("Baron escaped through ceiling");
            puts("PASS saved Baron steps out of shallow crater and traverses low room");
            I_Render3DScreenshotTo("stuckbaron-after.png");I_Quit();
        }return;
    }
    if(getenv("DOOM_TEST_DEMONSTUCK")){
        static int start=-1,last=-1;static mobj_t *trapped=NULL;static fixed_t originalX,originalY;
        if(gamestate!=GS_LEVEL||!players[0].mo)return;
        if(start<0){start=gametic;players[0].cheats|=CF_GODMODE;}
        int elapsed=gametic-start;
        if(last!=elapsed&&elapsed%35==0){last=elapsed;
            for(thinker_t *th=thinkercap.next;th!=&thinkercap;th=th->next){
                if(th->function.acp1!=(actionf_p1)P_MobjThinker)continue;
                mobj_t *m=(mobj_t*)th;
                if(!trapped&&m->type==MT_SERGEANT&&m->health>0&&m->z<0){trapped=m;originalX=m->x;originalY=m->y;}
                if(m->type==MT_SERGEANT&&m->health>0)printf("DEMON %d xyz %.2f %.2f %.2f floor %.2f target %d move %d\n",elapsed,m->x/(float)FRACUNIT,m->y/(float)FRACUNIT,m->z/(float)FRACUNIT,m->floorz/(float)FRACUNIT,m->target!=NULL,m->movedir);
            }
        }
        if(elapsed==20){
            extern fixed_t tmfloorz,tmceilingz,tmdropoffz;
            for(thinker_t *th=thinkercap.next;th!=&thinkercap;th=th->next){
                if(th->function.acp1!=(actionf_p1)P_MobjThinker)continue;
                mobj_t *m=(mobj_t*)th;if(m->type!=MT_SERGEANT||m->health<=0||m->z>=0)continue;
                for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx){
                    int ok=P_CheckPosition(m,m->x+dx*8*FRACUNIT,m->y+dy*8*FRACUNIT);
                    printf("PROBE %d %d clear %d floor %.1f ceiling %.1f drop %.1f radius %.1f\n",dx,dy,ok,tmfloorz/(float)FRACUNIT,tmceilingz/(float)FRACUNIT,tmdropoffz/(float)FRACUNIT,m->radius/(float)FRACUNIT);
                }
            }
            I_Render3DScreenshotTo("demonstuck-before.png");
        }
        if(elapsed>=210){
            if(!trapped||P_AproxDistance(trapped->x-originalX,trapped->y-originalY)<30*FRACUNIT)I_Error("Demon remained trapped at lower ledge");
            if(trapped->z!=-32*FRACUNIT)I_Error("Demon escaped by climbing the tall ledge");
            puts("PASS saved demon retreats from ledge and moves on the lower floor");
            I_Render3DScreenshotTo("demonstuck-after.png");I_Quit();}return;
    }
    if(getenv("DOOM_TEST_SAVED_ENV")){
        static int start=-1;if(gamestate!=GS_LEVEL||gametic<25)return;if(start<0){start=gametic;
            mobj_t *m=players[0].mo;printf("SAVED ENV E%dM%d position %.1f %.1f %.1f sector %d angle %u\n",gameepisode,gamemap,m->x/(float)FRACUNIT,m->y/(float)FRACUNIT,m->z/(float)FRACUNIT,(int)(m->subsector->sector-sectors),m->angle);
            extern void I_DebugSavedLiquid(void);I_DebugSavedLiquid();
            if(getenv("DOOM_TEST_ENV_LOOKDOWN"))I_Render3DLook(250);
        }
        if(gametic-start==210){extern void I_DebugSavedLiquid(void);I_DebugSavedLiquid();I_Render3DScreenshotTo(getenv("DOOM_TEST_SAVED_ENV"));}
        if(gametic-start>=215)I_Quit();return;
    }
    if(getenv("DOOM_TEST_KEY_HANDS")){
        static int start=-1,last=-1;if(gamestate!=GS_LEVEL||gametic<30)return;
        if(start<0)start=leveltime;
        int elapsed=leveltime-start,which=elapsed/35,phase=elapsed%35;
        if(which>=6){puts("PASS all six key-hand pickup sequences");I_Quit();return;}
        if(which!=last){last=which;players[0].cards[which]=0;P_GiveCard(&players[0],(card_t)which);}
        if(phase==10){static char name[40];sprintf(name,"key-hand-%d.png",which);I_Render3DScreenshotTo(name);}
        return;
    }
    if(getenv("DOOM_TEST_ROMERO_POPUP")){
        static int start=-1;if(gamestate!=GS_LEVEL||gametic<30)return;
        if(start<0){extern unsigned p_romero_serial;++p_romero_serial;start=leveltime;}
        int elapsed=leveltime-start;
        if(elapsed==12)I_Render3DScreenshotTo("romero-popup-shake.png");
        if(elapsed==30)I_Render3DScreenshotTo("romero-popup-fly.png");
        if(elapsed>48){puts("PASS Romero popup sequence");I_Quit();}return;
    }
    if(getenv("DOOM_TEST_ROMERO")){
        if(gamestate!=GS_LEVEL||gametic<25)return;
        mobj_t *p=players[0].mo;int saved=players[0].cheats;
        players[0].cheats=CF_GODMODE;
        mobj_t *r=P_SpawnMobj(p->x+64*FRACUNIT,p->y,p->z+32*FRACUNIT,MT_ROCKET);r->target=p;
        if(P_RomeroStick(r,1,0,0))I_Error("Disabled cheat stuck rocket");
        for(int twice=0;twice<3;++twice){
            const char *code="johnromerogod";
            while(*code){event_t e={ev_keydown,*code++,0,0};ST_Responder(&e);}
            if(!!(players[0].cheats&CF_ROMERO)!=(twice!=1))I_Error("Typed cheat toggle failed");
        }
        if(P_RomeroStick(r,0,0,1))I_Error("Rocket stuck to floor");
        if(!P_RomeroStick(r,1,0,0))I_Error("Enabled rocket did not stick");
        fixed_t x=r->x,y=r->y,z=r->z;
        for(int i=0;i<TICRATE/2-1;++i)P_MobjThinker(r);
        if(r->x!=x||r->y!=y||r->z!=z||r->threshold!=-32001)I_Error("Fuse did not hold rocket");
        P_MobjThinker(r);
        int children=0;
        for(thinker_t *th=thinkercap.next;th!=&thinkercap;th=th->next){
            if(th->function.acp1!=(actionf_p1)P_MobjThinker)continue;
            mobj_t *c=(mobj_t*)th;
            if(c!=r&&c->type==MT_ROCKET&&c->threshold==-32002){++children;
                if(P_RomeroStick(c,1,0,0))I_Error("Child rocket multiplied");
            }
        }
        if(children!=25)I_Error("Expected 25 child rockets, got %d",children);
        freeaim=true;tourpitch=.6f;
        P_RomeroDrunk(p);
        int drunk=0;unsigned directions=0;
        for(thinker_t *th=thinkercap.next;th!=&thinkercap;th=th->next){
            if(th->function.acp1!=(actionf_p1)P_MobjThinker)continue;
            mobj_t *c=(mobj_t*)th;
            if(c->type==MT_ROCKET&&c->threshold==-32002&&c->movecount==1){
                ++drunk;directions|=1u<<(c->angle>>29);
                if(c->momz<=0||c->reactiontime!=TICRATE/2)I_Error("Vertical aim or straight fuse failed");
                if(P_RomeroStick(c,1,0,0))I_Error("Drunk missile multiplied");
            }
        }
        if(drunk!=25||directions!=(1u<<(p->angle>>29)))I_Error("Forward launch/count failed");
        puts("PASS drunk rockets: 25 tagged missiles, upward aim and straight launch fuse, recursion rejected");
        players[0].cheats=saved;
        puts("PASS Romero: toggle gating, wall-only sticking, stationary fuse, exactly 25 nonrecursive children");I_Quit();return;
    }
    if(getenv("DOOM_TEST_VOXELS")){
        static int frame=0;if(gamestate!=GS_LEVEL||gametic<25)return;
        ++frame;
        if(frame==1){extern void I_TestVoxelModels(void);I_TestVoxelModels();
            mobj_t *p=players[0].mo;int a=p->angle>>ANGLETOFINESHIFT;
            mobj_t *m=P_SpawnMobj(p->x+128*finecosine[a],p->y+128*finesine[a],p->z,MT_POSSESSED);
            m->angle=p->angle+ANG180;paused=true;}
        if(frame==4)I_Render3DScreenshotTo("voxel-models.png");
        if(frame==8){puts("PASS native voxel GPU scene");I_Quit();}return;
    }
    if(getenv("DOOM_TEST_PS2_STYLE")){
        static int frame=0;if(gamestate!=GS_LEVEL||gametic<25)return;
        extern void I_TestPS2Style(int);
        ++frame;
        if(frame==1){paused=true;I_TestPS2Style(0);}
        if(frame==4)I_Render3DScreenshotTo("ps2-style-off.png");
        if(frame==6)I_TestPS2Style(1);
        if(frame==10)I_Render3DScreenshotTo("ps2-style-on.png");
        if(frame==12)I_TestPS2Style(0);
        if(frame==16)I_Render3DScreenshotTo("ps2-style-restored.png");
        if(frame==18){puts("PASS PS2 style GPU on/off rendering");I_Quit();}return;
    }
    if(getenv("DOOM_TEST_ENV_MENU")){
        static int frame=0;if(gamestate!=GS_LEVEL||gametic<25)return;
        ++frame;
        if(frame==1){extern int I_TestSettingsControls(void);if(!I_TestSettingsControls())I_Error("Settings control regression");puts("PASS menu dependencies, preserved child values, discard, sidebar and navigation");I_Render3DSettingsMenu();if(getenv("DOOM_TEST_F4_SEARCH")||getenv("DOOM_TEST_F4_SIDEBAR")){for(int i=0;i<5;++i)I_Render3DSettingsKey(SDL_SCANCODE_DOWN,0);I_Render3DSettingsKey(SDL_SCANCODE_RETURN,0);if(!getenv("DOOM_TEST_F4_SIDEBAR")){I_Render3DSettingsKey(SDL_SCANCODE_TAB,0);I_Render3DSettingsKey(SDL_SCANCODE_TAB,0);}}}
        if(frame==2&&getenv("DOOM_TEST_F4_SEARCH")){I_Render3DSettingsKey(SDL_SCANCODE_SLASH,0);I_Render3DSettingsText("rocket");}
        if(frame==4)I_Render3DScreenshotTo(getenv("DOOM_TEST_F4_SEARCH")?"f4-search.png":getenv("DOOM_TEST_F4_SIDEBAR")?"f4-scrolling-sidebar.png":"environment-menu.png");
        if(frame==5&&!getenv("DOOM_TEST_F4_SIDEBAR")&&!getenv("DOOM_TEST_F4_SEARCH"))I_Render3DSettingsKey(SDL_SCANCODE_TAB,0);
        if(frame==6&&getenv("DOOM_TEST_F4_SEARCH")){I_Render3DSettingsKey(SDL_SCANCODE_DELETE,0);I_Render3DSettingsText("qzx no matching option");}
        if(frame==8)I_Render3DScreenshotTo("destruction-menu.png");
        if(frame==10){puts("PASS environment and destruction menu render");I_Quit();}return;
    }
    if(getenv("DOOM_TEST_SOLID_PUFF")){
        if(gamestate!=GS_LEVEL||gametic<25)return;
        extern void I_TestElectricalFaults(void);I_TestElectricalFaults();
        extern void I_TestEnvironment(void);I_TestEnvironment();
        extern void I_TestOutdoorWind(void);I_TestOutdoorWind();
        extern void I_TestLiquidProjectiles(void);I_TestLiquidProjectiles();
        extern void I_TestRubbleSelection(void);I_TestRubbleSelection();
        extern void I_TestImpactOptions(void);I_TestImpactOptions();I_Quit();return;
    }
    if(getenv("DOOM_TEST_GLASS_HEIGHT")||getenv("DOOM_TEST_GLASS_SUPPORT")){
        if(gamestate!=GS_LEVEL||gametic<25)return;
        extern void P_ZMovement(mobj_t*);
        mobj_t puff={0};puff.type=MT_PUFF;puff.flags=MF_NOGRAVITY;
        puff.z=32*FRACUNIT;puff.floorz=128*FRACUNIT;puff.ceilingz=256*FRACUNIT;puff.momz=FRACUNIT;
        P_ZMovement(&puff);
        if(puff.z!=33*FRACUNIT)I_Error("Wall puff snapped up to original window floor");
        puff.z=160*FRACUNIT;puff.floorz=0;puff.ceilingz=128*FRACUNIT;
        P_ZMovement(&puff);
        if(puff.z!=161*FRACUNIT)I_Error("Wall puff snapped down to original ceiling");
        puts("PASS cosmetic puff retains impact height beside excavated sector planes");I_Quit();return;
    }
    if(getenv("DOOM_TEST_LAG5")){
        static int started=-1,last=-1,captured=0;
        if(gamestate!=GS_LEVEL||!players[0].mo)return;
        player_t* p=&players[0];mobj_t* m=p->mo;
        if(started<0){started=gametic;p->cheats|=CF_GODMODE;test_pursuit_guards();
            printf("LAG5 start %.1f %.1f %.1f angle %u\n",m->x/(float)FRACUNIT,m->y/(float)FRACUNIT,m->z/(float)FRACUNIT,m->angle);}
        int elapsed=gametic-started;
        if(getenv("DOOM_TEST_SOLID_CAPTURE")&&!captured&&elapsed>=15){captured=1;I_Render3DScreenshotTo("lag5-before.png");}
        if(elapsed>=35&&elapsed<140&&last!=gametic){
            last=gametic;double angle=m->angle*(6.283185307179586/4294967296.0);
            P_TryMove(m,m->x+(fixed_t)(cos(angle)*2*FRACUNIT),m->y+(fixed_t)(sin(angle)*2*FRACUNIT));
            if(elapsed%10==0)printf("LAG5 walking tic %d at %.1f %.1f\n",gametic,m->x/(float)FRACUNIT,m->y/(float)FRACUNIT);
        }
        if(getenv("DOOM_TEST_SOLID_CAPTURE")&&captured==1&&elapsed>=220){captured=2;I_Render3DScreenshotTo("lag5-after.png");}
        if(elapsed>=(getenv("DOOM_TEST_LAG5_LONG")?500:250)){puts("PASS lag5 walking playback");I_Quit();}
        return;
    }
    if(getenv("DOOM_TEST_ACTOR_GROUND")){
        extern int p_breakablewalls;
        if(gamestate!=GS_LEVEL||!players[0].mo||gametic<12)return;
        mobj_t victim=*players[0].mo,projectile={0},shooter={0};
        int types[]={MT_ROCKET,MT_BFG,MT_PLASMA,MT_TROOPSHOT,MT_BRUISERSHOT,MT_HEADSHOT,MT_FATSHOT,MT_TRACER,MT_ARACHPLAZ};
        extern void SV_FinishDestruction(void);
        p_breakablewalls=p_player_surface_damage=p_monster_surface_damage=1;
        p_throughwalls=p_breachdoors=1;p_wall_damage=100;
        shooter.type=MT_CYBORG;projectile.target=&shooter;
        for(int i=0;i<(int)(sizeof(types)/sizeof(types[0]));++i){
            float hit[6];int owner;
            if(SV_Trace(victim.x/(float)FRACUNIT,victim.y/(float)FRACUNIT,
                players[0].mo->z/(float)FRACUNIT+32,0,0,-160,hit,&owner)>=1)
                I_Error("Actor impact fixture has no supporting floor");
            victim.z=(fixed_t)(hit[2]*FRACUNIT);projectile.type=types[i];
            projectile.flags=MF_MISSILE;projectile.x=victim.x;projectile.y=victim.y;
            projectile.z=victim.z+40*FRACUNIT;
            int before=SV_SaveSize();
            SV_MonsterContact(&projectile,&victim);
            int excavated=SV_Explode(&projectile);SV_FinishDestruction();
            if(types[i]==MT_ROCKET){
                if(!excavated||SV_SaveSize()<=before)I_Error("Grounded rocket hit failed to excavate");
            }else if(excavated||SV_SaveSize()!=before)I_Error("Non-rocket actor hit excavated ground: %d",types[i]);
            int after=SV_SaveSize();SV_Blast(&projectile,128);SV_FinishDestruction();
            if(SV_SaveSize()!=after)I_Error("Actor impact duplicated explosion excavation");
        }
        projectile.type=MT_ROCKET;
        int before=SV_SaveSize();victim.z+=96*FRACUNIT;
        if(SV_ActorGroundImpact(&projectile,&victim)||SV_SaveSize()!=before)
            I_Error("Airborne actor excavated a distant floor");
        victim.z-=96*FRACUNIT;p_monster_surface_damage=0;
        if(SV_ActorGroundImpact(&projectile,&victim)||SV_SaveSize()!=before)
            I_Error("Monster surface damage toggle ignored");
        projectile.target=players[0].mo;p_player_surface_damage=0;
        if(SV_ActorGroundImpact(&projectile,&victim)||SV_SaveSize()!=before)
            I_Error("Player surface damage toggle ignored");
        // Exercise PIT_CheckThing through a real rocket/Spider collision too.
        p_player_surface_damage=p_monster_surface_damage=1;
        float floorHit[6];int floorOwner;
        if(SV_Trace(victim.x/(float)FRACUNIT,victim.y/(float)FRACUNIT,
            players[0].mo->z/(float)FRACUNIT+32,0,0,-160,floorHit,&floorOwner)>=1)
            I_Error("Spider fixture has no floor");
        players[0].mo->flags&=~(MF_SOLID|MF_SHOOTABLE);
        mobj_t *spider=P_SpawnMobj(victim.x,victim.y,(fixed_t)(floorHit[2]*FRACUNIT),MT_SPIDER);
        mobj_t *rocket=P_SpawnMobj(victim.x,victim.y,spider->z+32*FRACUNIT,MT_ROCKET);
        rocket->target=&shooter;rocket->momx=20*FRACUNIT;
        int health=spider->health;before=SV_SaveSize();
        int moved=P_TryMove(rocket,spider->x,spider->y);SV_FinishDestruction();
        if(moved||spider->health>=health||SV_SaveSize()<=before)
            I_Error("Cyberdemon rocket hitting Spider did not damage its supporting floor");
        int afterContact=SV_SaveSize();
        P_ExplodeMissile(rocket);SV_FinishDestruction();
        if(SV_SaveSize()!=afterContact)I_Error("Real rocket collision excavated twice");
        puts("PASS actor ground impacts: rockets only; BFG, plasma and six monster projectiles excluded; airborne exclusion, toggles, no duplicate blast");
        I_Quit();return;
    }
    if(getenv("DOOM_TEST_HOLE")){
        static int started=-1;static angle_t original;
        if(gamestate!=GS_LEVEL||!players[0].mo)return;
        mobj_t *m=players[0].mo;
        if(started<0){started=gametic;original=m->angle;players[0].cheats|=CF_GODMODE;
            printf("HOLE position %.2f %.2f %.2f angle %u\n",m->x/(float)FRACUNIT,m->y/(float)FRACUNIT,m->z/(float)FRACUNIT,m->angle);}
        int elapsed=gametic-started;
        if(elapsed==15)I_Render3DScreenshotTo("hole-front.png");
        if(elapsed==25)m->angle=original-ANG45/3;
        if(elapsed==30)I_Render3DScreenshotTo("hole-left.png");
        if(elapsed==40)m->angle=original+ANG45/3;
        if(elapsed==45)I_Render3DScreenshotTo("hole-right.png");
        if(elapsed==55){puts("PASS HOLE save inspection playback");I_Quit();}
        return;
    }
    if(getenv("DOOM_TEST_LAG3")){
        static int started=-1,lastShot=-1;static angle_t originalAngle;
        if(gamestate!=GS_LEVEL||!players[0].mo)return;
        player_t* p=&players[0];
        if(started<0){started=gametic;p->cheats|=CF_GODMODE;
            weapontype_t weapon=getenv("DOOM_TEST_RUBBLE_ROCKET")?wp_missile:getenv("DOOM_TEST_RUBBLE_BFG")?wp_bfg:wp_plasma;
            p->weaponowned[weapon]=true;p->ammo[am_cell]=600;p->ammo[am_misl]=60;
            p->readyweapon=weapon;p->pendingweapon=wp_nochange;P_SetPsprite(p,ps_weapon,weaponinfo[weapon].readystate);
            originalAngle=p->mo->angle;
            freeaim=true;tourpitch=-.3f;puts("LAG3 concrete plasma");}
        int elapsed=gametic-started;
        if(getenv("DOOM_TEST_SOLID_CAPTURE")&&elapsed==20)I_Render3DScreenshotTo("lag3-before.png");
        if(elapsed>=35&&elapsed<(getenv("DOOM_TEST_RUBBLE")?36:185)&&elapsed/3!=lastShot){
            if(getenv("DOOM_TEST_SOLID_SWEEP")){
                tourpitch=-.3f+.10f*sinf(elapsed*.17f);
                p->mo->angle=originalAngle+(int)(sinf(elapsed*.11f)*(ANG45/12));
            }
            P_FireWeapon(p);lastShot=elapsed/3;
        }
        if(getenv("DOOM_TEST_ROCKET_REFERENCE")){
            if(elapsed==37)I_Render3DScreenshotTo("rocket-reference-launch.png");
            if(elapsed==42)I_Render3DScreenshotTo("rocket-reference-flight.png");
            if(elapsed==47)I_Render3DScreenshotTo("rocket-reference-trail.png");
        }
        if(getenv("DOOM_TEST_RUBBLE_CLOSE")&&elapsed==60){
            double angle=p->mo->angle*(6.283185307179586/4294967296.0);
            P_TryMove(p->mo,p->mo->x+(fixed_t)(40*FRACUNIT*cos(angle)),p->mo->y+(fixed_t)(40*FRACUNIT*sin(angle)));
        }
        if(getenv("DOOM_TEST_SOLID_CAPTURE")&&elapsed==240)I_Render3DScreenshotTo("lag3-after.png");
        if(getenv("DOOM_TEST_RUBBLE")&&elapsed==110)I_Render3DScreenshotTo("rubble-cooling.png");
        if(getenv("DOOM_TEST_RUBBLE")&&elapsed==(getenv("DOOM_TEST_RUBBLE_BFG")?100:65))I_Render3DScreenshotTo(getenv("DOOM_TEST_RUBBLE_BFG")?"rubble-bfg-live.png":getenv("DOOM_TEST_RUBBLE_ROCKET")?"rubble-rocket-live.png":"rubble-plasma-live.png");
        if(elapsed>=260){puts("PASS lag3 plasma playback");I_Quit();}
        return;
    }
    if(getenv("DOOM_TEST_LAG2")){
        static int started=-1;
        if(gamestate!=GS_LEVEL||!players[0].mo)return;
        player_t* p=&players[0];
        if(started<0){started=gametic;p->cheats|=CF_GODMODE;puts("LAG2 idle");}
        int elapsed=gametic-started;
        if(elapsed==100)puts("LAG2 gunfire");
        if(elapsed>=100&&elapsed<200&&elapsed%15==0)P_FireWeapon(p);
        if(elapsed==200)puts("LAG2 stair movement");
        if(elapsed>=200&&elapsed<260){
            double angle=p->mo->angle*(6.283185307179586/4294967296.0);
            int direction=elapsed<230?1:-1;
            P_TryMove(p->mo,p->mo->x+(fixed_t)(cos(angle)*direction*FRACUNIT),
                           p->mo->y+(fixed_t)(sin(angle)*direction*FRACUNIT));
        }
        if(getenv("DOOM_TEST_SOLID_CAPTURE")&&elapsed==280)I_Render3DScreenshotTo("lag2-stairs.png");
        if(elapsed>=300){puts("PASS lag2 playback");I_Quit();}
        return;
    }
    if(getenv("DOOM_TEST_LAGBUTTON")){
        static int started=-1;
        if(gamestate!=GS_LEVEL||!players[0].mo)return;
        if(started<0){
            started=gametic;players[0].cheats|=CF_GODMODE;
            mobj_t* m=players[0].mo;
            printf("LAGBUTTON player %.1f %.1f %.1f angle %u map %d/%d\n",m->x/(float)FRACUNIT,m->y/(float)FRACUNIT,m->z/(float)FRACUNIT,m->angle,gameepisode,gamemap);
            for(int i=0;i<numlines;++i)if(lines[i].special){
                line_t* l=&lines[i];
                double x=((double)l->v1->x+l->v2->x)/2/FRACUNIT,y=((double)l->v1->y+l->v2->y)/2/FRACUNIT;
                if(hypot(x-m->x/(double)FRACUNIT,y-m->y/(double)FRACUNIT)<600)
                    printf("LAGBUTTON line %d special %d tag %d midpoint %.1f %.1f\n",i,l->special,l->tag,x,y);
            }
        }
        static int used=0;
        if(!used&&gametic-started>=20){used=1;P_UseLines(&players[0]);}
        static int captured=0;
        if(getenv("DOOM_TEST_SOLID_CAPTURE")&&!captured&&gametic-started>=390){captured=1;I_Render3DScreenshotTo("lagbutton-restored.png");}
        if(gametic-started>=400){puts("PASS lagbutton playback");I_Quit();}
        return;
    }
    if(getenv("DOOM_TEST_SOLID_MOVERS")){
        static int sectorIndex=-1,start;static fixed_t base;
        static float origin[3],direction[2],before;
        if(gamestate!=GS_LEVEL||!players[0].mo||gametic<12)return;
        if(sectorIndex<0){
            p_throughwalls=p_breachdoors=1;p_wall_damage=100;
            for(int i=0;i<numlines;++i){
                line_t* l=&lines[i];
                if(!l->backsector||l->backsector==l->frontsector||
                   l->backsector->ceilingheight>l->backsector->floorheight||
                   l->frontsector->ceilingheight-l->frontsector->floorheight<96*FRACUNIT)continue;
                float dx=(l->v2->x-l->v1->x)/(float)FRACUNIT,dy=(l->v2->y-l->v1->y)/(float)FRACUNIT,len=sqrtf(dx*dx+dy*dy);
                if(len<64)continue;
                float mx=(l->v1->x/(float)FRACUNIT+l->v2->x/(float)FRACUNIT)*.5f;
                float my=(l->v1->y/(float)FRACUNIT+l->v2->y/(float)FRACUNIT)*.5f;
                float z=l->backsector->ceilingheight/(float)FRACUNIT+40,hit[6];int owner;
                origin[0]=mx+dy/len*16;origin[1]=my-dx/len*16;origin[2]=z;
                direction[0]=-dy/len;direction[1]=dx/len;
                before=64*SV_Trace(origin[0],origin[1],z,direction[0]*64,direction[1]*64,0,hit,&owner);
                if(before<12||before>20)continue;
                sectorIndex=(int)(l->backsector-sectors);base=l->backsector->ceilingheight;
                SV_Impact(hit,owner,24);break;
            }
            if(sectorIndex<0)I_Error("No closed door found for mover test");
            {extern void SV_FinishDestruction(void);SV_FinishDestruction();}
            start=gametic;
        }
        int elapsed=gametic-start;
        int height=elapsed<=16?elapsed*2:elapsed<=32?(32-elapsed)*2:0;
        sectors[sectorIndex].ceilingheight=base+height*FRACUNIT;
        P_ChangeSector(&sectors[sectorIndex],false);
        float hit[6];int owner;
        float depth=64*SV_Trace(origin[0],origin[1],origin[2]+height,direction[0]*64,direction[1]*64,0,hit,&owner);
        if(depth<before+5)I_Error("Door damage failed to follow sector at height %d",height);
        if(elapsed>=33){puts("PASS ordinary moving door: anchored hole retained through opening and closing.");I_Quit();}
        return;
    }
    if(getenv("DOOM_TEST_SOLID_MAPS")){
        static int phase,start;
        static float saveRay[5],saveDepth;
        if(gamestate!=GS_LEVEL||!players[0].mo||gametic<12)return;
        mobj_t* m=players[0].mo;
        if(!phase){
            if(!SV_MapMode()||!SV_Active())I_Error("Map volume mode not active");
            if(P_GlobalDigEnabled())I_Error("Legacy and solid geometry systems both enabled");
#ifdef DOOM_TEST_REAL_STARTUP
            if(M_CheckParm("-digglobal"))I_Error("Real startup injected legacy destruction");
            {extern int W_CheckNumForName(char*);if(W_CheckNumForName("DIGROCK")<0)I_Error("Concrete material missing from real startup");}
#endif
            p_throughwalls=1;p_breachdoors=1;p_wall_damage=100;
            float x=m->x/(float)FRACUNIT,y=m->y/(float)FRACUNIT,z=m->z/(float)FRACUNIT+40;
            float hit[6],best[6],distance=1;int owner=0;
            const float dirs[4][2]={{1,0},{0,1},{-1,0},{0,-1}};
            for(int d=0;d<4;++d){
                float f=SV_Trace(x,y,z,dirs[d][0]*2048,dirs[d][1]*2048,0,hit,&owner);
                if(f<distance){distance=f;memcpy(best,hit,sizeof(best));}
            }
            if(distance>=1)I_Error("No wall found for ordinary map impact");
            m->angle=R_PointToAngle2(m->x,m->y,(fixed_t)(best[0]*FRACUNIT),(fixed_t)(best[1]*FRACUNIT));
            SV_Impact(best,0,24);
            {extern void SV_FinishDestruction(void);SV_FinishDestruction();}
            {
                float dx=best[0]-x,dy=best[1]-y,length=sqrtf(dx*dx+dy*dy);
                float f=SV_Trace(x,y,z,dx/length*4096,dy/length*4096,0,hit,&owner);
                if(f*4096<length+5)I_Error("Ordinary map impact did not remove wall: before %.2f after %.2f",length,f*4096);
                printf("Map impact ray depth before %.2f after %.2f\n",length,f*4096);
                saveRay[0]=x;saveRay[1]=y;saveRay[2]=z;saveRay[3]=dx/length;saveRay[4]=dy/length;saveDepth=f*4096;
            }
            int size=SV_SaveSize();unsigned char* bytes=malloc(size);
            if(SV_Save(bytes)!=size)I_Error("Map volume save size mismatch");
            SV_Load(bytes,size);free(bytes);
            float floorhit[6];
            if(SV_Trace(x+32,y,z,0,0,-128,floorhit,&owner)<1)SV_Impact(floorhit,owner,16);
            printf("PASS ordinary map impact/save test E%dM%d\n",gameepisode,gamemap);
            phase=1;start=gametic;
        }
        if(phase==1&&gametic-start>=12){I_Render3DScreenshotTo("solid-map.png");phase=2;}
        if(phase==2&&gametic-start>=16){
            if(!getenv("DOOM_TEST_SOLID_SAVE"))I_Quit();
            G_SaveGame(5,"Solid maps native save");
            {extern void G_DoSaveGame(void);extern boolean sendsave;sendsave=false;G_DoSaveGame();}
            phase=3;start=gametic;return;
        }
        if(phase==3&&gametic-start>=4){G_LoadGame("doomsav5.dsg");phase=4;return;}
        if(phase==4&&gameaction==ga_nothing){
            float hit[6];int owner;
            float depth=4096*SV_Trace(saveRay[0],saveRay[1],saveRay[2],saveRay[3]*4096,saveRay[4]*4096,0,hit,&owner);
            if(fabsf(depth-saveDepth)>.1f)I_Error("Native save lost solid map damage");
            puts("PASS solid maps full native save/load retained geometry.");
            I_Quit();
        }
        return;
    }
    if(getenv("DOOM_TEST_SOLID_FIRE")){
        static int start=-1,shots=0,captured=0;
        int shotCount=getenv("DOOM_TEST_SOLID_SHOTS")?atoi(getenv("DOOM_TEST_SOLID_SHOTS")):4;
        if(shotCount<1||shotCount>64)shotCount=4;
        if(gamestate!=GS_LEVEL||!players[0].mo||gametic<12)return;
        player_t *p=&players[0];
        if(start<0){
            start=gametic;p->cheats|=CF_GODMODE;
            if(SV_MapMode()){
                p->weaponowned[wp_missile]=true;p->ammo[am_misl]=50;
                p->readyweapon=wp_missile;p->pendingweapon=wp_nochange;
                P_SetPsprite(p,ps_weapon,S_MISSILE);
                p->mo->angle=ANG180;p_throughwalls=p_breachdoors=1;
                if(getenv("DOOM_TEST_SOLID_DOOR")){
                    for(int i=0;i<numlines;++i){
                        line_t* l=&lines[i];
                        if(!l->backsector||l->backsector==l->frontsector||
                           l->backsector->ceilingheight>l->backsector->floorheight||
                           l->frontsector->ceilingheight-l->frontsector->floorheight<64*FRACUNIT)continue;
                        float dx=(l->v2->x-l->v1->x)/(float)FRACUNIT,dy=(l->v2->y-l->v1->y)/(float)FRACUNIT,len=sqrtf(dx*dx+dy*dy);
                        if(len<64)continue;
                        fixed_t mx=(fixed_t)(((double)l->v1->x+l->v2->x)*.5),my=(fixed_t)(((double)l->v1->y+l->v2->y)*.5);
                        fixed_t x=mx+(fixed_t)(dy/len*96*FRACUNIT),y=my-(fixed_t)(dx/len*96*FRACUNIT);
                        if(!P_CheckPosition(p->mo,x,y))continue;
                        P_UnsetThingPosition(p->mo);p->mo->x=x;p->mo->y=y;p->mo->z=l->frontsector->floorheight;
                        P_SetThingPosition(p->mo);p->mo->floorz=l->frontsector->floorheight;p->mo->ceilingz=l->frontsector->ceilingheight;
                        p->mo->angle=R_PointToAngle2(x,y,mx,my);p->viewz=p->mo->z+41*FRACUNIT;break;
                    }
                }
            }
        }
        if(shots<shotCount&&gametic-start>=20+shots*35){printf("SOLID FIRE shot %d tic %d\n",shots,gametic);P_FireWeapon(p);++shots;}
        if(getenv("DOOM_TEST_SOLID_CAPTURE")&&shots>captured&&gametic-start>=45+(shots-1)*35){
            static char name[64];snprintf(name,sizeof(name),"solid-shot-%d.png",shots);I_Render3DScreenshotTo(name);captured=shots;
        }
        if(gametic-start>=40+shotCount*35){puts("PASS solid real weapon firing profile");I_Quit();}return;
    }
    if(getenv("DOOM_TEST_SOLID_PERF")){
        static int phase,start,shot;
        if(gamestate!=GS_LEVEL||!players[0].mo||gametic<12)return;
        if(!phase){SV_Use(&players[0]);start=gametic;phase=1;}
        if(!shot&&gametic-start>=15){float point[6]={56,96,0,0,0,1};SV_Impact(point,0,18);shot=1;}
        if(phase==1&&gametic-start>=60){SV_Use(&players[0]);phase=2;}
        if(gametic-start>=120){puts("PASS solid door motion profile");I_Quit();}return;
    }
    if(getenv("DOOM_TEST_SOLID_GAMEPLAY")){
        static int phase,savedTic;
        if(gamestate!=GS_LEVEL||!players[0].mo||gametic<12||gameaction!=ga_nothing)return;
        mobj_t *m=players[0].mo;
        if(!phase){
            if(!SV_Active())I_Error("Solid gameplay test not active");
            float hit[6];int owner;
            if(SV_Trace(56,96,42,160,0,0,hit,&owner)>=.5f||owner!=1)I_Error("Solid door ray not blocked");
            if(P_TryMove(m,128*FRACUNIT,96*FRACUNIT))I_Error("Solid door walking not blocked");
            mobj_t *enemy=P_SpawnMobj(208*FRACUNIT,96*FRACUNIT,0,MT_TROOP);
            int health=enemy->health;
            P_LineAttack(m,0,512*FRACUNIT,0,5);
            if(enemy->health!=health||P_CheckSight(m,enemy))I_Error("Solid door did not block shot/sight");
            P_RemoveMobj(enemy);
            SV_Use(&players[0]);for(int i=0;i<60;++i)SV_Tick();
            for(int x=56;x<=200;x+=2)if(!P_TryMove(m,x*FRACUNIT,96*FRACUNIT))I_Error("Open solid door blocks at %d",x);
            for(int x=200;x>=56;x-=2)if(!P_TryMove(m,x*FRACUNIT,96*FRACUNIT))I_Error("Open solid door blocks return at %d",x);
            SV_Use(&players[0]);for(int i=0;i<60;++i)SV_Tick();
            mobj_t *rocket=P_SpawnMobj(80*FRACUNIT,96*FRACUNIT,42*FRACUNIT,MT_ROCKET);
            rocket->momx=64*FRACUNIT;SV_Missile(rocket);
            if(rocket->flags&MF_MISSILE)I_Error("Rocket failed to collide with volume");P_RemoveMobj(rocket);
            float cut[6]={116,96,40,-1,0,0};SV_Impact(cut,1,48);
            for(int x=56;x<=200;x+=2)if(!P_TryMove(m,x*FRACUNIT,96*FRACUNIT))I_Error("Blasted solid door blocks at %d",x);
            for(int x=200;x>=56;x-=2)if(!P_TryMove(m,x*FRACUNIT,96*FRACUNIT))I_Error("Blasted door return blocks %d",x);
            enemy=P_SpawnMobj(208*FRACUNIT,96*FRACUNIT,0,MT_TROOP);health=enemy->health;
            P_LineAttack(m,0,512*FRACUNIT,0,5);
            if(enemy->health>=health||!P_CheckSight(m,enemy))I_Error("Blasted door still blocks shot/sight");P_RemoveMobj(enemy);
            G_SaveGame(5,"Solid geometry gameplay");{extern void G_DoSaveGame(void);extern boolean sendsave;sendsave=false;G_DoSaveGame();}savedTic=gametic;phase=1;return;
        }
        if(phase==1){if(gametic<savedTic+4)return;G_LoadGame("doomsav5.dsg");phase=2;return;}
        if(phase==2){
            for(int x=56;x<=200;x+=2)if(!P_TryMove(m,x*FRACUNIT,96*FRACUNIT))I_Error("Loaded solid door blocks %d",x);
            for(int x=200;x>=56;x-=2)if(!P_TryMove(m,x*FRACUNIT,96*FRACUNIT))I_Error("Loaded solid return blocks %d",x);
            float cutFloor[6]={56,96,0,0,0,1};SV_Impact(cutFloor,0,18);SV_Refresh(m);
            if(m->floorz>=0||m->floorz< -8*FRACUNIT)I_Error("Excavated floor support outside closed cell");
            {extern void P_ZMovement(mobj_t*);for(int i=0;i<70;++i){SV_Refresh(m);P_ZMovement(m);}}
            if(m->z< -8*FRACUNIT||m->z>0)I_Error("Player fell out of solid floor");
            float cutCeiling[6]={56,96,208,0,0,-1};SV_Impact(cutCeiling,0,18);SV_Refresh(m);
            if(m->ceilingz<=208*FRACUNIT||m->ceilingz>216*FRACUNIT)I_Error("Excavated ceiling support invalid");
            players[0].damagecount=0;players[0].bonuscount=0;players[0].health=m->health=100;
            puts("PASS solid gameplay: door use, collision, rockets, hitscan, sight, two-way walking, native save/load, floor/ceiling support.");
            savedTic=gametic;phase=3;return;
        }
        if(phase==3){if(gametic<savedTic+25)return;I_Render3DScreenshotTo("solid-gameplay.png");phase=4;return;}
        I_Quit();return;
    }
    if(getenv("DOOM_TEST_MISSINGWALL")){
        static int phase,sideCapture;
        if(phase==3){players[0].mo->angle=ANG90;if(gametic<sideCapture)return;phase=2;}
        if(gamestate!=GS_LEVEL||!players[0].mo||gametic<12)return;
        if(!phase&&getenv("DOOM_TEST_BREACH_ENCLOSURE")){
            // The shared vertex is on the enclosure, never inside removed
            // volume. Body-fit tolerances must not punch through this skin.
            int checks=0;
            for(int id=0;id<numlines;++id)for(int side=0;side<2;++side){
                if(lines[id].sidenum[side]<0||!P_GlobalDigBreachFace(id,side))continue;
                vertex_t *ends[2]={lines[id].v1,lines[id].v2};
                for(int e=0;e<2;++e)for(int other=0;other<numlines;++other){
                    if(other==id||(lines[other].v1!=ends[e]&&lines[other].v2!=ends[e]))continue;
                    for(int z=-56;z<=216;z+=4){
                        float margin=P_GlobalDigVoidMargin(other,ends[e]->x/(float)FRACUNIT,ends[e]->y/(float)FRACUNIT,(float)z);
                        if(margin>0)I_Error("Breach removed enclosing vertex %d/%d z=%d",id,other,z);
                        ++checks;
                    }
                }
            }
            if(!checks)I_Error("Enclosure test found no breaches");
            printf("Breach enclosure: %d boundary samples retained.\n",checks);
        }
        if(!phase&&getenv("DOOM_TEST_SIDE_PASSAGE")){
            p_throughwalls=1;p_breachdoors=1;
            for(int n=0;n<80;++n)for(int u=0;u<=32;u+=8)for(int h=0;h<=72;h+=8)global_hit(472,0,u,h);
            printf("SIDE bounds sectors 3 %d/%d 4 %d/%d 27 %d/%d margin low %.3f high %.3f\n",sectors[3].floorheight/FRACUNIT,sectors[3].ceilingheight/FRACUNIT,sectors[4].floorheight/FRACUNIT,sectors[4].ceilingheight/FRACUNIT,sectors[27].floorheight/FRACUNIT,sectors[27].ceilingheight/FRACUNIT,P_GlobalDigBreachMargin(472,0,16,.1f),P_GlobalDigBreachMargin(472,0,16,56));
            if(!P_GlobalDigBreachRay(472,1360,-3392,32,0,1,0))I_Error("Door side failed to breach to next boundary");
            int bytes=P_GlobalDigSaveSize();unsigned char *saved=malloc(bytes);P_GlobalDigSave(saved);P_GlobalDigReset();P_GlobalDigLoad(saved,bytes);free(saved);
            mobj_t *m=players[0].mo;P_UnsetThingPosition(m);m->x=1360*FRACUNIT;m->y=-3420*FRACUNIT;m->z=0;P_SetThingPosition(m);m->floorz=0;m->ceilingz=72*FRACUNIT;
            for(int y=-3420;y<=-3328;y+=2){if(!P_TryMove(m,1360*FRACUNIT,y*FRACUNIT))I_Error("Side passage blocks player y=%d floor=%d ceil=%d",y,tmfloorz/FRACUNIT,tmceilingz/FRACUNIT);m->z=m->floorz;}
            for(int y=-3328;y>=-3420;y-=2){if(!P_TryMove(m,1360*FRACUNIT,y*FRACUNIT))I_Error("Side passage reverse blocked y=%d",y);m->z=m->floorz;}
            puts("Door side: full excavation to next sidedef, ray, save/load and two-way walking passed.");m->angle=ANG90;sideCapture=gametic+4;phase=3;return;
        }
        if(!phase&&getenv("DOOM_TEST_EXPOSED_ENDS")){
            if(gameepisode!=1||gamemap!=1)I_Error("Wrong exposed ends fixture");
            for(int id=472;id<=473;++id){
                float before=P_GlobalDigDepth(id,0,16,32);
                for(int n=0;n<4;++n)global_hit(id,0,16,32);
                if(P_GlobalDigDepth(id,0,16,32)<=before)I_Error("Exposed door side %d rejected impacts",id);
            }
            mobj_t shot=*players[0].mo;shot.type=MT_ROCKET;shot.x=1360*FRACUNIT;shot.y=-3456*FRACUNIT;shot.subsector=R_PointInSubsector(shot.x,shot.y);
            int room=(int)(shot.subsector->sector-sectors);float before=P_GlobalDigFlatDepth(room,0,1360,-3456);
            P_GlobalDigFlatImpact(&shot,0);P_GlobalDigImpact(&shot);
            if(P_GlobalDigFlatDepth(room,0,1360,-3456)<=before)I_Error("Exposed door floor rejected impacts");
            float floor=0,ceiling=0;P_GlobalDigBreachRoomBounds(4,&floor,&ceiling);
            if(ceiling<72)I_Error("Exposed door roof has no enclosing height");
            puts("Exposed door sides and floor accept impacts; enclosing roof bounds passed.");
            I_Render3DLook(-400);phase=2;return;
        }
        if(!phase&&getenv("DOOM_TEST_WALLGLITCH")){
            if(!P_GlobalDigWallJoined(469,0,1)||!P_GlobalDigWallJoined(471,0,1))I_Error("Mixed backing faces were not joined");
            for(int h=8;h<72;h+=4){
                if(fabsf(P_GlobalDigDepth(469,0,32,h)-P_GlobalDigDepth(471,0,0,h))>.01f||
                   fabsf(P_GlobalDigDepth(471,0,128,h)-P_GlobalDigDepth(470,0,0,h))>.01f)I_Error("Jamb seam depths differ at %d",h);
            }
            fixed_t original=sectors[4].ceilingheight;unsigned rev=P_GlobalDigWallRevision(469,0);
            sectors[4].ceilingheight+=16*FRACUNIT;
            if(P_GlobalDigWallRevision(469,0)==rev)I_Error("Stationary jamb cache ignored door motion");
            sectors[4].ceilingheight=original;
            if(P_GlobalDigWallRevision(469,0)!=rev)I_Error("Door motion cache did not restore");
            puts("Mixed door/wall joins: both seam depths and moving-neighbor invalidation passed.");
            if(getenv("DOOM_TEST_JAMB_LEFT"))players[0].mo->angle+=ANG45/2;
            if(getenv("DOOM_TEST_JAMB_RIGHT"))players[0].mo->angle-=ANG45/2;
            if(getenv("DOOM_TEST_JAMB_OPEN")){sectors[4].ceilingheight=72*FRACUNIT;phase=2;return;}
        }
        if(!phase&&getenv("DOOM_TEST_DOOR_OPEN")){sectors[26].ceilingheight=124*FRACUNIT;phase=2;return;}
        if(!phase&&getenv("DOOM_TEST_MISSING_OFF")){extern int p_breakablewalls;p_breakablewalls=0;phase=2;return;}
        if(phase==2||!phase){
            if(getenv("DOOM_TEST_SEETHROUGH"))for(int id=143;id<=155;++id)for(int side=0;side<2;++side){
                if(lines[id].sidenum[side]<0)continue;
                float b[4];int found=P_GlobalDigBounds(id,side,b);
                printf("FACE %d/%d breach=%d cut=%d bounds=%.1f %.1f %.1f %.1f\n",id,side,P_GlobalDigBreachFace(id,side),found,b[0],b[1],b[2],b[3]);
            }
            mobj_t *m=players[0].mo;printf("MISSINGWALL E%dM%d pos %.2f %.2f %.2f sector %d angle %u\n",gameepisode,gamemap,m->x/(double)FRACUNIT,m->y/(double)FRACUNIT,m->z/(double)FRACUNIT,(int)(m->subsector->sector-sectors),m->angle);I_Render3DScreenshotTo("missingwall.png");phase=1;return;}
        I_Quit();return;
    }
    if(getenv("DOOM_TEST_SEAMS_SAVE")){
        static int phase;
        if(gamestate!=GS_LEVEL||!players[0].mo||gametic<12)return;
        if(!phase){I_Render3DLook(400);phase=1;return;}
        if(phase==1){I_Render3DScreenshotTo("seams.png");phase=2;return;}I_Quit();return;
    }
    if(getenv("DOOM_TEST_STUCK_SAVE")){
        static int last=-1;
        if(gamestate!=GS_LEVEL||!players[0].mo)return;
        players[0].cheats|=CF_GODMODE;
        if(gametic!=last&&(gametic<5||gametic%70==0)){
            last=gametic;int n=0;
            for(thinker_t *th=thinkercap.next;th!=&thinkercap;th=th->next){
                if(th->function.acp1!=(actionf_p1)P_MobjThinker)continue;
                mobj_t *m=(mobj_t*)th;
                if(m->type!=MT_SHOTGUY||m->health<=0)continue;
                fprintf(stderr,"SERGEANT tic=%d id=%d x=%.3f y=%.3f z=%.3f floor=%.3f dir=%d state=%d target=%d\n",gametic,n++,m->x/(double)FRACUNIT,m->y/(double)FRACUNIT,m->z/(double)FRACUNIT,m->floorz/(double)FRACUNIT,m->movedir,(int)(m->state-states),m->target!=NULL);
            }
        }
        if(gametic>350)I_Quit();return;
    }

#endif // GPU-only scene/input fixtures

#ifdef DOOM_RENDER3D
    if(getenv("DOOM_CAPTURE_IMPACTS")&&gamestate==GS_LEVEL){
        static int start=-1,shot=0,capture=0,menu=0;player_t *p=&players[0];
        if(start<0){
            line_t *face=0;
            for(int i=0;i<numlines;++i){line_t *l=&lines[i];
                if(l->special==1&&l->backsector&&l->backsector->floorheight==l->backsector->ceilingheight){face=l;break;}}
            if(!face)I_Error("No impact capture wall");
            double dx=(double)face->dx/FRACUNIT,dy=(double)face->dy/FRACUNIT,len=sqrt(dx*dx+dy*dy);
            fixed_t x=(fixed_t)(((double)face->v1->x+face->v2->x)/2+dy/len*96*FRACUNIT);
            fixed_t y=(fixed_t)(((double)face->v1->y+face->v2->y)/2-dx/len*96*FRACUNIT);
            P_TeleportMove(p->mo,x,y);p->mo->z=p->mo->floorz;p->viewz=p->mo->z+VIEWHEIGHT;
            p->mo->angle=R_PointToAngle2(x,y,(face->v1->x+face->v2->x)/2,(face->v1->y+face->v2->y)/2);
            p->cheats|=CF_GODMODE;start=gametic;R_SetViewSize(11,0);
        }
        int t=gametic-start;
        if(shot<3&&t>=10+shot*15){P_LineAttack(p->mo,p->mo->angle,MISSILERANGE,0,5);++shot;}
        if(shot==3&&t>=65){P_SpawnPlayerMissile(p->mo,MT_ROCKET);++shot;}
        int extended=getenv("DOOM_CAPTURE_FLUID_PROJECTILES")!=NULL;
        if(extended&&shot==4&&t>=105){P_SpawnPlayerMissile(p->mo,MT_PLASMA);++shot;}
        if(extended&&shot==5&&t>=145){P_SpawnPlayerMissile(p->mo,MT_BFG);++shot;}
        const int captures[]={12,27,42,72,76,83,100,112,130,155,180,210};
        if(capture<(extended?12:7)&&t>=captures[capture]){I_Render3DScreenshot();++capture;}
        if(!extended&&t>=95&&!menu){I_Render3DSettingsMenu();for(int i=0;i<2;++i)I_Render3DSettingsKey(SDL_SCANCODE_TAB,0);menu=1;}
        if(t>(extended?225:115))I_Quit();return;
    }
    if(getenv("DOOM_CAPTURE_DOORS")&&gamestate==GS_LEVEL){
        static int start=-1,last=-1,closed=0,shots=0,types=0;static line_t *face;static fixed_t x,y;
        player_t *p=&players[0];
        if(start<0){
            for(int i=0;i<numlines;++i){line_t *l=&lines[i];sector_t *sec=l->backsector;
                if(l->special==1&&sec&&!sec->tag&&!sec->special&&!sec->specialdata&&sec->floorheight==sec->ceilingheight){
                    if(!face||hypot((double)l->dx,l->dy)<hypot((double)face->dx,face->dy))face=l;
                    if(!getenv("DOOM_CAPTURE_SMALL_DOOR"))break;
                }}
            if(!face)I_Error("No door for capture");
            fprintf(stderr,"Door test width %.1f units\n",hypot((double)face->dx,face->dy)/FRACUNIT);
            double dx=(double)face->dx/FRACUNIT,dy=(double)face->dy/FRACUNIT,len=sqrt(dx*dx+dy*dy);
            x=(fixed_t)(((double)face->v1->x+face->v2->x)/2+dy/len*96*FRACUNIT);
            y=(fixed_t)(((double)face->v1->y+face->v2->y)/2-dx/len*96*FRACUNIT);
            P_TeleportMove(p->mo,x,y);p->mo->z=p->mo->floorz;p->viewz=p->mo->z+VIEWHEIGHT;
            p->mo->angle=R_PointToAngle2(x,y,(face->v1->x+face->v2->x)/2,(face->v1->y+face->v2->y)/2);
            p->cheats|=CF_GODMODE;start=gametic;R_SetViewSize(11,0);EV_VerticalDoor(face,p->mo);
        }
        int t=gametic-start;if(last==t)return;last=t;

        if(t==8||t==12||t==22||t==30||t==40||t==65||t==145||t==153||t==163||t==175||t==225){fprintf(stderr,"Door capture tic %d height %d thinker %p hits %d\n",t,face->backsector->ceilingheight/FRACUNIT,face->backsector->specialdata,face->backsector->rocketdoorhits);I_Render3DScreenshot();}
        if(t>=75&&!closed){EV_VerticalDoor(face,p->mo);closed=1;}
        if(t>=140&&!types){
            types=1;
            sector_t *sec=face->backsector;int original=face->special,tag=sec->tag;
            const int manual[]={1,31,117,118,26,27,28,32,33,34};
            mobj_t rocket={0};rocket.type=MT_ROCKET;rocket.target=p->mo;rocket.x=x;rocket.y=y;rocket.z=sec->floorheight+48*FRACUNIT;rocket.height=8*FRACUNIT;
            p_destructibledoors=1;
            for(int i=0;i<10;++i){face->special=manual[i];sec->rocketdoorhits=0;p_keydoorshield=1;
                P_RocketDoorImpact(&rocket,face);
                if(sec->rocketdoorhits!=(i<4?1:0))I_Error("Manual/key shield classification failed %d",manual[i]);
                sec->rocketdoorhits=0;p_keydoorshield=0;P_RocketDoorImpact(&rocket,face);
                if(sec->rocketdoorhits!=1)I_Error("Unlocked shield toggle failed %d",manual[i]);
            }
            line_t *trigger=face==lines?lines+1:lines;int ts=trigger->special,tt=trigger->tag;
            const int remote[]={29,63,103,111,114,46,99,133,134,136};
            face->special=0;sec->tag=trigger->tag=19222;
            for(int i=0;i<10;++i){trigger->special=remote[i];sec->rocketdoorhits=0;p_keydoorshield=p_switchdoorshield=1;
                P_RocketDoorImpact(&rocket,face);if(sec->rocketdoorhits)I_Error("Remote shield failed %d",remote[i]);
                p_keydoorshield=p_switchdoorshield=0;P_RocketDoorImpact(&rocket,face);
                if(sec->rocketdoorhits!=1)I_Error("Remote blowout disabled shield failed %d",remote[i]);
            }
            trigger->special=ts;trigger->tag=tt;sec->tag=tag;face->special=original;sec->rocketdoorhits=0;
            p_keydoorshield=p_switchdoorshield=1;
            puts("PASS manual, fast, key and remote door classification and independent shields");
        }
        if(shots<3&&t>=150+10*shots){
            ++shots;
            mobj_t rocket={0};rocket.type=MT_ROCKET;rocket.target=p->mo;rocket.x=x;rocket.y=y;
            rocket.z=face->backsector->floorheight+48*FRACUNIT;rocket.height=8*FRACUNIT;
            if(shots==1){p_destructibledoors=0;P_RocketDoorImpact(&rocket,face);if(face->backsector->rocketdoorhits)I_Error("Disabled blowout counted a hit");}
            p_destructibledoors=1;
            /* Exercise the renderer's real solid-wall collision callback. */
            double dx=(double)face->dx/FRACUNIT,dy=(double)face->dy/FRACUNIT,len=sqrt(dx*dx+dy*dy);
            rocket.x=(face->v1->x+face->v2->x)/2+(fixed_t)(dy/len*8*FRACUNIT);
            rocket.y=(face->v1->y+face->v2->y)/2-(fixed_t)(dx/len*8*FRACUNIT);
            rocket.momx=(fixed_t)(-dy/len*20*FRACUNIT);rocket.momy=(fixed_t)(dx/len*20*FRACUNIT);
            rocket.radius=11*FRACUNIT;rocket.subsector=R_PointInSubsector(rocket.x,rocket.y);
            rocket.floorz=rocket.subsector->sector->floorheight;rocket.ceilingz=rocket.subsector->sector->ceilingheight;
            if(!R_DoorRocketImpact)I_Error("No door impact callback");
            if(shots==1){
                extern int P_DigImpact(mobj_t *);int original=face->special;face->special=26;p_keydoorshield=1;
                if(P_DigImpact(&rocket)||face->backsector->rocketdoorhits)I_Error("Shield did not intercept excavation");
                face->special=original;I_Render3DScreenshot();puts("PASS shield intercepted rocket before excavation");
            }
            R_DoorRocketImpact(&rocket);
            if(face->backsector->rocketdoorhits!=shots)I_Error("Door did not count exactly one rocket hit");
        }
        if(t>230){
            if(face->backsector->rocketdoorhits!=3||face->backsector->ceilingheight-face->backsector->floorheight<56*FRACUNIT)I_Error("Third rocket did not clear door passage");
            EV_VerticalDoor(face,p->mo);
            {int special=face->special;char *message=p->message;face->special=26;
             EV_VerticalDoor(face,p->mo);face->special=special;
             if(p->message!=message)I_Error("Destroyed door still demands key");}
            if(face->backsector->specialdata)I_Error("Blown door can close again");
            {sector_t *sec=face->backsector;int tag=sec->tag;line_t trigger={0};trigger.tag=sec->tag=19222;
             EV_DoDoor(&trigger,close);if(sec->specialdata)I_Error("Remote trigger restarted blown door");sec->tag=tag;
             unsigned char *data=malloc(numsectors+8);int n=P_SaveDoorDamage(data);sec->rocketdoorhits=0;P_LoadDoorDamage(data,n);free(data);
             if(sec->rocketdoorhits!=3)I_Error("Blown door state lost on reload");}
            puts("PASS door blowout: disabled default, three hits, clear passage, permanently open");I_Quit();
        }return;
    }
    if(getenv("DOOM_CAPTURE_SSG_FIDGET")) {
        static int captured=-1;
        if(test_tic!=captured&&(test_tic==205||test_tic==207||test_tic==210||test_tic==215||test_tic==275||test_tic==280)) {
            captured=test_tic;I_Render3DScreenshot();
        }
    }

    if(getenv("DOOM_CAPTURE_BARREL_AUDIT")&&gamestate==GS_LEVEL){
        static int begun=-1,last=-1;player_t *p=&players[0];
        if(begun<0){begun=gametic;p->cheats|=CF_GODMODE;R_SetViewSize(11,0);}
        if(last==gametic)return;last=gametic;int t=gametic-begun;
        int phase=t/160,local=t%160;
        if(local==5){int w=phase==0?wp_pistol:phase==1?wp_chaingun:wp_shotgun;p->weaponowned[w]=true;p->readyweapon=w;p->pendingweapon=wp_nochange;p->ammo[am_clip]=200;p->ammo[am_shell]=50;P_SetPsprite(p,ps_weapon,weaponinfo[w].readystate);}
        if(local>=20&&local<120&&(local-20)%(phase==0?14:phase==1?4:35)==0)P_FireWeapon(p);
        if(local==125)I_Render3DScreenshotTo(phase==0?"audit-pistol-fumes.png":phase==1?"audit-chaingun-fumes.png":"audit-shotgun-fumes.png");
        if(t==479){puts("PASS barrel smoke capture");I_Quit();}return;
    }
    if(getenv("DOOM_CAPTURE_WEAPON_DETAILS")&&gamestate==GS_LEVEL){
        static int begun=-1,last=-1;player_t *p=&players[0];
        if(begun<0){begun=gametic;p->cheats|=CF_GODMODE;R_SetViewSize(11,0);}
        if(last==gametic)return;last=gametic;int t=gametic-begun;
        if(t==5||t==105||t==205){int w=t==5?wp_shotgun:t==105?wp_supershotgun:wp_chainsaw;p->weaponowned[w]=true;p->readyweapon=w;p->pendingweapon=wp_nochange;p->ammo[am_shell]=50;P_SetPsprite(p,ps_weapon,weaponinfo[w].readystate);}
        if(t==20||t==120)P_FireWeapon(p);
        if(t==215&&R_SawHit){mobj_t *v=P_SpawnMobj(p->mo->x,p->mo->y,ONFLOORZ,MT_TROOP);R_SawHit(p,v);P_RemoveMobj(v);}
        if(t==25)I_Render3DScreenshotTo("fluid-muzzle-smoke.png");
        if(t==42)I_Render3DScreenshotTo("fluid-chamber-smoke.png");
        if(t==152)I_Render3DScreenshotTo("fluid-ssg-smoke.png");
        if(t==260)I_Render3DScreenshotTo("fluid-saw-details.png");
        if(t==270){puts("PASS weapon details rendered");I_Quit();}return;
    }
    if(getenv("DOOM_CAPTURE_ORIGINAL_SWITCH")&&gamestate==GS_LEVEL){
        static int begun=-1,last=-1;int t;player_t *p=&players[0];
        if(begun<0){begun=gametic;p->cheats|=CF_GODMODE;R_SetViewSize(11,0);for(int w=0;w<NUMWEAPONS;++w)p->weaponowned[w]=true;for(int a=0;a<NUMAMMO;++a)p->ammo[a]=200;}
        if(last==gametic)return;last=gametic;t=gametic-begun;
        if(t>=35&&t<665&&(t-35)%70==0)p->pendingweapon=(t-35)/70;
        if(t>=35&&t<665){int phase=(t-35)%70;
            if(phase==7||phase==23||phase==29||phase==36||phase==52){
                printf("Switch capture: requested weapon %d phase %d\n",(t-35)/70,phase);I_Render3DScreenshot();
            }
        }
        if(t==675){puts("Original switch capture sequence passed.");I_Quit();}
        return;
    }
    if(getenv("DOOM_TEST_SWITCH_CLOAK")&&gamestate==GS_LEVEL){
        static int begun=-1,last=-1;int t;player_t *p=&players[0];
        if(begun<0){begun=gametic;p->cheats|=CF_GODMODE;R_SetViewSize(11,0);for(int w=0;w<NUMWEAPONS;++w)p->weaponowned[w]=true;for(int a=0;a<NUMAMMO;++a)p->ammo[a]=200;}
        if(last==gametic)return;last=gametic;t=gametic-begun;
        if(t>=35&&t<350&&(t-35)%35==0)p->pendingweapon=(t-35)/35;
        if(t>=35&&t<350&&((t-35)%35==7||(t-35)%35==23))I_Render3DScreenshot();
        if(t==355){p->powers[pw_invisibility]=500;}
        if(t==360)I_Render3DScreenshot();
        if(t==365)p->powers[pw_invisibility]=8;
        if(t==380){I_Render3DScreenshot();puts("Weapon switch and invisibility capture sequence passed.");I_Quit();}
        return;
    }
    if(getenv("DOOM_TEST_KEY_LIGHTS")&&gamestate==GS_LEVEL&&gametic>20){
        extern void I_TestKeyLights(void);I_TestKeyLights();I_Quit();return;
    }
    if(getenv("DOOM_TEST_BROKEN_FLICKER")&&gamestate==GS_LEVEL&&gametic>20){
        extern void I_TestBrokenFlicker(void);I_TestBrokenFlicker();I_Quit();return;
    }
    if(getenv("DOOM_TEST_MENU")) {
        static int last=-1,phase=0,start=-1;
        if(start<0)start=gametic;
        if(last==gametic)return;last=gametic;
        int t=gametic-start;
        if(t>=10&&phase==0){I_Render3DScreenshot();phase++;}
        else if(t>=15&&phase==1){key(ev_keydown,KEY_ESCAPE);phase++;}
        else if(t>=20&&phase==2){I_Render3DScreenshot();phase++;}
        else if(t>=25&&phase==3){key(ev_keydown,KEY_DOWNARROW);phase++;}
        else if(t>=30&&phase==4){key(ev_keydown,KEY_ENTER);phase++;}
        else if(t>=35&&phase==5){I_Render3DScreenshot();phase++;}
        else if(t>=40&&phase==6){key(ev_keydown,KEY_BACKSPACE);phase++;}
        else if(t>=45&&phase==7){key(ev_keydown,KEY_UPARROW);phase++;}
        else if(t>=50&&phase==8){key(ev_keydown,KEY_ENTER);phase++;}
        else if(t>=55&&phase==9){I_Render3DScreenshot();phase++;}
        else if(t>=60&&phase==10){key(ev_keydown,KEY_ENTER);phase++;}
        else if(t>=65&&phase==11){key(ev_keydown,KEY_ENTER);phase++;}
        if(phase==12&&gamestate==GS_LEVEL){puts("Title, main menu, options, episode and new-game navigation passed.");I_Quit();}
        if(t>350)I_Error("Startup menu navigation failed phase=%d",phase);
        return;
    }
    if(getenv("DOOM_TEST_GALLERY")&&gamestate==GS_LEVEL){
        static int begun=-1,last=-1,phase=0;int t;player_t* p=&players[0];
        if(begun<0){begun=gametic;p->cheats|=CF_GODMODE;R_SetViewSize(11,0);}
        if(last==gametic)return;last=gametic;t=gametic-begun;
        if(t>=10&&phase==0){key(ev_keydown,'w');phase=1;}
        if(t>=25&&phase==1){P_UseLines(p);phase=2;}
        if(t>=80&&phase==2){key(ev_keyup,'w');phase=3;}
        if(t>=90&&phase==3){if(p->mo->subsector->sector-sectors!=2)I_Error("Gallery traversal: sector=%d x=%d y=%d door=%d",(int)(p->mo->subsector->sector-sectors),p->mo->x/FRACUNIT,p->mo->y/FRACUNIT,sectors[3].ceilingheight/FRACUNIT);I_Render3DScreenshot();phase=4;}
        if(t>=110&&phase==4){p->mo->angle+=ANG180;phase=5;}
        if(t>=125&&phase==5){I_Render3DScreenshot();phase=6;}
        if(t>=145){puts("Material gallery loaded; working door and room traversal passed.");I_Quit();}
        return;
    }
    if(getenv("DOOM_TEST_KEYS")&&gamestate==GS_LEVEL){
        static int begun=-1,last=-1;static mobj_t* cards[3];static unsigned event;
        extern unsigned p_keypickup_serial[MAXPLAYERS];
        extern int I_TestKeyLight(mobj_t*);
        player_t* p=&players[0];int t;
        if(begun<0){
            int i;double angle=p->mo->angle*(6.283185307179586/4294967296.0);begun=gametic;
            p->cheats|=CF_GODMODE;R_SetViewSize(11,0);
            for(i=0;i<3;++i){
                fixed_t x=p->mo->x+(fixed_t)((cos(angle)*96-sin(angle)*(i-1)*48)*FRACUNIT);
                fixed_t y=p->mo->y+(fixed_t)((sin(angle)*96+cos(angle)*(i-1)*48)*FRACUNIT);
                cards[i]=P_SpawnMobj(x,y,ONFLOORZ,(mobjtype_t)(MT_MISC4+i));
            }
            p->cards[it_redcard]=0;event=p_keypickup_serial[0];
        }
        t=gametic-begun;
        if(last==gametic)return;last=gametic;
        if(t==35)I_Render3DScreenshot();
        if(t==50){int i;for(i=0;i<3;++i)if(!I_TestKeyLight(cards[i]))I_Error("Keycard light missing");}
        if(t==60){cards[1]->z=p->mo->z;P_TouchSpecialThing(cards[1],p->mo);if(!p->cards[it_redcard]||p_keypickup_serial[0]!=event+1)I_Error("Key pickup notification missing");P_GiveCard(p,it_redcard);if(p_keypickup_serial[0]!=event+1)I_Error("Duplicate key notification");}
        if(t==70&&I_TestKeyLight(cards[1]))I_Error("Collected key left a light behind");
        if(t==64||t==80||t==110||t==165||t==180)I_Render3DScreenshot();
        if(t==135){int i,mapped=0;for(i=0;i<numlines;++i)if(lines[i].flags&ML_MAPPED)++mapped;if(mapped==0||mapped==numlines)I_Error("Automap visibility discovery invalid");key(ev_keydown,KEY_TAB);}
        if(t==136)key(ev_keyup,KEY_TAB);
        if(t==145){if(!automapactive)I_Error("Automap did not open");I_Render3DScreenshot();}
        if(t==155)key(ev_keydown,KEY_TAB);
        if(t==156)key(ev_keyup,KEY_TAB);
        if(t>=190){if(automapactive)I_Error("Automap did not close");puts("Keycard lighting, pickup event, duplicate suppression, light removal and automap discovery passed.");I_Quit();}
        return;
    }
    if(getenv("DOOM_EFFECTS_OUT")&&gamestate==GS_LEVEL){extern void I_TestEffectsPreview(int);I_TestEffectsPreview(test_tic);return;}
    if(getenv("DOOM_TEST_BREACHES")){test_breaches();return;}
    if(getenv("DOOM_TEST_SURFACES")){test_surfaces();return;}
    if(getenv("DOOM_TEST_GLOBAL_DIGGING")){test_global_digging();return;}
    if(getenv("DOOM_TEST_DIGGING")){test_digging();return;}
    if(getenv("DOOM_TEST_SETTINGS")){test_settings();return;}
    if(getenv("DOOM_TEST_PHOTO_AUTO")){
        static int stage=0,kind=0,wait=0;static mobj_t *subject;
        extern void A_PosAttack(mobj_t *);extern void A_Explode(mobj_t *);
        if(gamestate!=GS_LEVEL||!players[0].mo)return;
        if(stage==0){
            players[0].cheats|=CF_GODMODE;
            r_photoauto=0;P_PhotoEvent(1,players[0].mo);if(r_photoevent)I_Error("Disabled auto photo triggered");
            r_photoauto=1;r_photoscope=2;P_PhotoEvent(1,players[0].mo);if(r_photoevent)I_Error("Monster scope accepted player");
            r_photoscope=0;r_photomask=0;P_PhotoEvent(1,players[0].mo);if(r_photoevent)I_Error("Disabled event triggered");
            r_photomask=31;stage=1;
        }
        if(stage==1){
            mobj_t *p=players[0].mo;r_photocooldown=0;r_photomask=1<<kind;
            subject=P_SpawnMobj(p->x+48*FRACUNIT,p->y,p->z,kind==3?MT_BARREL:MT_POSSESSED);
            subject->target=p;
            if(kind==0)A_PosAttack(subject);
            if(kind==1)P_DamageMobj(subject,p,p,1);
            if(kind==2)P_DamageMobj(subject,p,p,20);
            if(kind==3)A_Explode(subject);
            if(kind==4)P_DamageMobj(subject,p,p,1000);
            if(r_photoevent!=(1<<kind))I_Error("Wrong photo event %d expected %d",r_photoevent,1<<kind);
            stage=2;wait=0;
        }else if(stage==2){
            if(++wait>100)I_Error("Auto photo did not open");
            if(r_photoactive==1){
                if(I_PhotoSubject()!=subject)I_Error("Auto photo did not focus event actor");
                I_PhotoKey(SDL_SCANCODE_ESCAPE);
                P_PhotoEvent(1,players[0].mo);if(r_photoevent)I_Error("Photo resume cooldown failed");
                if(++kind==5){puts("PASS auto photo: shooting, damage, death, barrel, gib, filters, focus and cooldown");I_Quit();}
                stage=1;
            }
        }
        return;
    }
    if(getenv("DOOM_TEST_PHOTO")){
        static int stage=0,frames=0,frozen=0;static fixed_t x,y,z;static angle_t angle;static mobj_t *photoZombie;
        if(gamestate!=GS_LEVEL||!players[0].mo)return;
        if(stage==0){
            x=players[0].mo->x;y=players[0].mo->y;z=players[0].mo->z;angle=players[0].mo->angle;
            photoZombie=P_SpawnMobj(x+FRACUNIT,y,z,MT_POSSESSED);
            I_PhotoKey(SDL_SCANCODE_F8);if(!r_photoactive)I_Error("Photo mode did not open");frozen=leveltime;stage=1;
        }
        ++frames;
        if(stage<4&&(leveltime!=frozen||players[0].mo->x!=x||players[0].mo->y!=y||players[0].mo->z!=z||players[0].mo->angle!=angle))I_Error("Photo mode changed gameplay state");
        if(frames==15)I_Render3DScreenshotTo("photo-player.png");
        if(frames==20){I_PhotoMove(160,-50);I_PhotoZoom(3);I_PhotoKey(SDL_SCANCODE_D);I_PhotoKey(SDL_SCANCODE_C);stage=2;}
        if(frames==30){
            extern const char *I_PhotoNotice(void);
            extern int I_PhotoSavedOK(void);
            if(!I_PhotoNotice()||!I_PhotoSavedOK()||!strstr(I_PhotoNotice(),"photo-player.png"))I_Error("Missing photo save location");
            I_Render3DScreenshotTo("photo-dof.png");
            if(I_PhotoNotice())I_Error("Screenshot notice leaked into next capture");
        }
        if(frames==35){I_PhotoKey(SDL_SCANCODE_TAB);if(I_PhotoSubject()!=photoZombie)I_Error("Photo Tab did not select nearest zombieman");I_PhotoKey(SDL_SCANCODE_H);stage=3;}
        if(frames==45){I_Render3DScreenshotTo("photo-clean.png");}
        if(frames==50){I_PhotoKey(SDL_SCANCODE_LEFTBRACKET);stage=4;}
        if(stage==4&&leveltime>frozen){
            if(leveltime!=frozen+1||!r_photoactive)I_Error("Left bracket did not advance exactly one tick");
            I_PhotoKey(SDL_SCANCODE_RIGHTBRACKET);stage=5;
        }
        if(stage==5&&leveltime>frozen+1){
            if(leveltime!=frozen+2||!r_photoactive)I_Error("Right bracket did not advance exactly one tick");
            stage=6;
        }
        if(stage==6&&frames>65){
            if(leveltime!=frozen+2)I_Error("Photo mode did not freeze after stepping");
            I_PhotoKey(SDL_SCANCODE_ESCAPE);if(r_photoactive)I_Error("Photo mode did not close");stage=7;
        }
        if(stage==7&&leveltime>frozen+2){puts("PASS photo frame stepping, orbit/zoom, frozen world, DOF/colour controls, clean view and resume");I_Quit();}
        if(frames>250)I_Error("Photo mode failed to resume");return;
    }
    if(getenv("DOOM_TEST_WHEEL")){test_wheel();return;}


    if(getenv("DOOM_TEST_TOASTY")){
        doom_toasty_state state={0x746f6173u};int seen=0;
        for(unsigned map=1;map<=90;++map){
            int fired=0;
            for(int gib=1;gib<=30;++gib)if(doom_toasty_gib(&state,map)){
                if(gib>3)I_Error("Toasty fired after third gib");
                ++fired;seen|=1<<(gib-1);
            }
            if(fired!=1)I_Error("Toasty did not fire exactly once per level");
        }
        if(seen!=7)I_Error("Toasty did not select all three gib positions");
        puts("PASS Toasty once per level on random first, second or third gib");I_Quit();return;
    }
    if(getenv("DOOM_TEST_DIRECTOR_EXIT")){
        extern void G_DirectorRecord(const char*);
        static int stage,start;
        if(stage==0&&gamestate==GS_LEVEL&&gameaction==ga_nothing){G_DirectorRecord("test_director_exit");stage=1;}
        else if(stage==1&&demorecording){start=gametic;stage=2;}
        else if(stage==2&&gametic-start>10){G_ExitLevel();stage=3;start=gametic;}
        else if(stage==3&&gametic-start>5){
            if(demorecording||gamestate!=GS_DEMOSCREEN||!menuactive)I_Error("Director exit did not open main menu");
            puts("PASS director level exit saves take and returns to main menu");I_Quit();
        }return;
    }
    if(getenv("DOOM_TEST_DIRECTOR")){
        extern int M_DirectorTest(int);extern float I_DirectorPitch(void);extern void I_DirectorSetPitch(float);
        static int stage=0,start=0;static fixed_t rx,ry,rz;static angle_t ra;static int rammo;
        if(gameaction!=ga_nothing||gamestate!=GS_LEVEL)return;
        if(stage==0){if(!M_DirectorTest(0))I_Error("Director wall placement failed");stage=1;start=gametic;}
        else if(stage==1&&gametic-start>10){I_Render3DScreenshotTo("director-menu.png");stage=2;start=gametic;}
        else if(stage==2&&gametic-start>5){M_DirectorTest(1);stage=3;start=gametic;}
        else if(stage==3&&gametic-start>10){I_Render3DScreenshotTo("director-setup.png");stage=4;start=gametic;}
        else if(stage==4&&gametic-start>5){if(!M_DirectorTest(2))I_Error("Director setup persistence/start failed");stage=5;}
        else if(stage==5&&demorecording){key(ev_keydown,KEY_UPARROW);key(ev_keydown,KEY_RCTRL);I_DirectorSetPitch(.25f);stage=6;start=gametic;}
        else if(stage==6&&gametic-start>35){key(ev_keyup,KEY_UPARROW);key(ev_keyup,KEY_RCTRL);stage=7;start=gametic;}
        else if(stage==7&&gametic-start>20){rx=players[0].mo->x;ry=players[0].mo->y;rz=players[0].mo->z;ra=players[0].mo->angle;rammo=players[0].ammo[am_clip];
            if(!M_DirectorTest(3)||!M_DirectorTest(4))I_Error("Director stop/play failed");stage=8;start=gametic;}
        else if(stage==8&&demoplayback&&gametic-start>20){I_Render3DScreenshotTo("director-playback.png");stage=9;}
        else if(stage==9&&!demoplayback){if(!M_DirectorTest(5))I_Error("Director replay did not return to menu");
            if(players[0].mo->x!=rx||players[0].mo->y!=ry||players[0].mo->z!=rz||players[0].mo->angle!=ra)I_Error("Director replay movement diverged");
            if(players[0].ammo[am_clip]!=rammo||rammo>=50)I_Error("Director shooting replay diverged");
            if(fabsf(I_DirectorPitch()-.25f)>.001f)I_Error("Director pitch did not round trip");
            stage=10;start=gametic;}
        else if(stage==10&&gametic-start>8){I_Render3DScreenshotTo("director-takes.png");stage=11;start=gametic;}
        else if(stage==11&&gametic-start>5){if(!M_DirectorTest(6))I_Error("Director delete/cancel failed");puts("PASS director placement, setup save/clear/reload, per-map take browser, exact movement/pitch/shooting replay and stop reset");I_Quit();}
        if(stage>=8&&gametic-start>350)I_Error("Director replay timed out");
        return;
    }
    if(getenv("DOOM_TEST_ARCADE")){
        extern int M_ArcadeTest(int);
        static int astage=-2,atime=0;
        if(gamestate!=GS_LEVEL||gameaction!=ga_nothing)return;
        if(astage==-2){M_ArcadeTest(10);astage=-1;atime=gametic;}
        else if(astage==-1&&gametic-atime>10){I_Render3DScreenshotTo("arcade-main-menu.png");astage=-3;atime=gametic;}
        else if(astage==-3&&gametic-atime>4){astage=0;}
        else if(astage==0){if(M_ArcadeTest(0)<1)I_Error("Arcade map discovery failed");astage=1;atime=gametic;}
        else if(astage==1&&gametic-atime>12){I_Render3DScreenshotTo("arcade-browser.png");astage=10;atime=gametic;}
        else if(astage==10&&gametic-atime>4){if(!M_ArcadeTest(11)||!M_ArcadeTest(12))I_Error("Arcade leaderboard/time thresholds failed");astage=11;atime=gametic;}
        else if(astage==11&&gametic-atime>8){I_Render3DScreenshotTo("arcade-level-scores.png");astage=12;atime=gametic;}
        else if(astage==12&&gametic-atime>4){if(!M_ArcadeTest(1))I_Error("Arcade start failed");astage=2;atime=gametic;}
        else if(astage==2&&gametic-atime>12){if(!M_ArcadeTest(2))I_Error("Arcade UV pistol start failed");if(!M_ArcadeTest(3))I_Error("Arcade scoring failed");if(!M_ArcadeTest(9))I_Error("Arcade accuracy or forced classic rules failed");astage=3;atime=gametic;}
        else if(astage==3&&gametic-atime>12){I_Render3DScreenshotTo("arcade-score.png");G_ExitLevel();astage=4;atime=gametic;}
        else if(astage==4&&gametic-atime>12){if(!M_ArcadeTest(4))I_Error("Arcade completion failed");I_Render3DScreenshotTo("arcade-results.png");astage=9;atime=gametic;}
        else if(astage==9&&gametic-atime>5){if(!M_ArcadeTest(5))I_Error("Arcade name/save/reload failed");if(!M_ArcadeTest(6))I_Error("Arcade restart failed");astage=5;atime=gametic;}
        else if(astage==5&&gametic-atime>12){P_DamageMobj(players[consoleplayer].mo,NULL,NULL,10000);astage=6;atime=gametic;}
        else if(astage==6&&gametic-atime>12){if(!M_ArcadeTest(7))I_Error("Arcade death handling failed");if(!M_ArcadeTest(8))I_Error("Arcade normal-game reset failed");puts("PASS arcade map browser, UV pistol start, scoring, completion, name entry, persistence, death and reset");I_Quit();}
        return;
    }
    if(getenv("DOOM_TEST_BINDINGS")){
        static int stage;
        if(gamestate!=GS_LEVEL||gameaction!=ga_nothing)return;
        extern void I_TestTimeKeys(void),M_StartControlPanel(void),M_ClearMenus(void);
        extern boolean M_Responder(event_t*);
        if(stage==0){
            I_TestTimeKeys();
            extern void D_ProcessEvents(void);D_ProcessEvents();
            /* Exercise remapped core actions, not just displayed labels. */
            extern boolean AM_Responder(event_t*);
            int oldMap=key_map,oldPause=key_pause,oldWeapon=key_weapon[2];
            event_t action={ev_keydown,'l',0,0};key_map='l';AM_Responder(&action);
            if(!automapactive)I_Error("Remapped automap did not open");
            AM_Responder(&action);if(automapactive)I_Error("Remapped automap did not close");key_map=oldMap;
            ticcmd_t cmd;key_weapon[2]='j';action.data1='j';G_Responder(&action);G_BuildTiccmd(&cmd);
            if(!(cmd.buttons&BT_CHANGE)||((cmd.buttons&BT_WEAPONMASK)>>BT_WEAPONSHIFT)!=2)I_Error("Remapped weapon slot ignored");
            action.type=ev_keyup;G_Responder(&action);key_weapon[2]=oldWeapon;
            key_pause='k';action.type=ev_keydown;action.data1='k';G_Responder(&action);G_BuildTiccmd(&cmd);
            if(!(cmd.buttons&BT_SPECIAL)||!(cmd.buttons&BTS_PAUSE))I_Error("Remapped pause ignored");key_pause=oldPause;
            int oldLight=key_flashlight,oldSlow=key_bullettime;
            M_StartControlPanel();
            event_t e={ev_keydown,'c',0,0};M_Responder(&e);
            e.data1=KEY_ENTER;M_Responder(&e);
            for(int i=0;i<10;++i){e.data1=KEY_DOWNARROW;M_Responder(&e);}
            e.data1=KEY_ENTER;M_Responder(&e);e.data1='x';M_Responder(&e);
            if(key_flashlight!='x'||key_bullettime!=oldLight)I_Error("Controls conflict swap failed");
            e.data1=KEY_ENTER;M_Responder(&e);e.data1=KEY_ESCAPE;M_Responder(&e);
            if(key_flashlight!='x')I_Error("Controls cancel changed binding");
            e.data1=KEY_BACKSPACE;M_Responder(&e);
            if(key_flashlight)I_Error("Controls unbind failed");
            key_flashlight=oldLight;key_bullettime=oldSlow;
            extern void M_SaveDefaults(void);M_SaveDefaults();
            /* Q must reach the binding screen instead of the gameplay wheel. */
            for(int i=0;i<4;++i){e.data1=KEY_DOWNARROW;M_Responder(&e);}
            e.data1=KEY_ENTER;M_Responder(&e);e.data1='b';M_Responder(&e);
            if(key_wheel!='b')I_Error("Weapon wheel missing from Controls");
            extern char *defaultfile;
            FILE *bindings=fopen(defaultfile,"r");char bindingName[80];int bindingValue,foundWheel=0;
            if(!bindings)I_Error("Bindings were not saved");
            char bindingLine[256];while(fgets(bindingLine,sizeof(bindingLine),bindings))
                if(sscanf(bindingLine,"%79s %d",bindingName,&bindingValue)==2&&!strcmp(bindingName,"key_wheel")&&bindingValue=='b')foundWheel=1;
            fclose(bindings);if(!foundWheel)I_Error("Wheel binding did not persist");
            extern int (*M_ControlsExtraKey)(int,int);
            int oldLean=M_ControlsExtraKey(0,-1);
            for(int i=0;i<14;++i){e.data1=KEY_DOWNARROW;M_Responder(&e);}
            e.data1=KEY_ENTER;M_Responder(&e);e.data1='b';M_Responder(&e);
            if(M_ControlsExtraKey(0,-1)!='b'||key_wheel!=oldLean)I_Error("Lean/wheel binding conflict swap failed");
            key_wheel='q';M_ControlsExtraKey(0,oldLean);M_SaveDefaults();
            /* Help is navigable and cannot clear an unrelated binding. */
            e.data1=KEY_TAB;M_Responder(&e);e.data1=KEY_BACKSPACE;M_Responder(&e);
            if(key_wheel!='q')I_Error("Shortcut reference changed a binding");
            e.data1=KEY_TAB;M_Responder(&e);
            for(int i=0;i<14;++i){e.data1=KEY_DOWNARROW;M_Responder(&e);}
            puts("PASS controls menu: wheel, PDA, lean, conflict swap, cancel, unbind, shortcut reference; SDL F/X and remapped wheel/PDA");
            stage=1;return;
        }
        if(stage==1){++stage;I_Render3DScreenshotTo("controls-menu.png");return;}
        if(stage==2){++stage;event_t help={ev_keydown,KEY_TAB,0,0};M_Responder(&help);return;}
        if(stage==3){++stage;I_Render3DScreenshotTo("controls-shortcuts.png");return;}
        M_ClearMenus();I_Quit();return;
    }
    if(getenv("DOOM_TEST_PEEK")){
        if(gamestate!=GS_LEVEL||gameaction!=ga_nothing)return;
        extern void I_TestCornerPeek(void);
        extern int I_TestSettingsControls(void);
        I_TestCornerPeek();if(!I_TestSettingsControls())I_Error("Peek binding menu regression");
        puts("PASS peek hold/release, opposed keys, smoothing, player unchanged, pause/demo guards, remapping, config roundtrip, binding menu and wall clipping");I_Quit();return;
    }
    if(getenv("DOOM_CAPTURE_HELMETS")){
        static int start=-1;
        extern int st_helmet_style;
        extern const unsigned char *ST_HelmetFace(int);
        if(gamestate!=GS_LEVEL||gameaction!=ga_nothing)return;
        if(start<0){
            start=gametic;
            for(int style=1;style<=4;++style){
                st_helmet_style=style;
                for(int i=0;i<42;++i)if(!ST_HelmetFace(i))I_Error("Missing helmet face");
            }
            st_helmet_style=1;
        }
        if(gametic-start==10)I_Render3DScreenshotTo("helmet-silver.png");
        if(gametic-start==12)st_helmet_style=2;
        if(gametic-start==22)I_Render3DScreenshotTo("helmet-tan.png");
        if(gametic-start>24){st_helmet_style=0;puts("PASS 42 faces per helmet (four styles) and live switching");I_Quit();}return;
    }
    if(getenv("DOOM_CAPTURE_PEEK")){
        static int start=-1;
        if(gamestate!=GS_LEVEL||gameaction!=ga_nothing)return;
        if(start<0){start=gametic;I_Render3DPeekKey(SDL_SCANCODE_C,1);}
        if(gametic-start==20)I_Render3DScreenshotTo("corner-lean-right.png");
        if(gametic-start>23){I_Render3DPeekReset();I_Quit();}return;
    }
#endif
    if(getenv("DOOM_TEST_SIGIL_ROUTE")){test_sigil_route();return;}
#ifdef DOOM_RENDER3D
    if(stage==14&&test_tic>=475){
        if(gamestate!=GS_INTERMISSION)I_Error("Exit notice fixture did not enter intermission");
        if(test_tic==475)I_Render3DScreenshot();
        if(test_tic>=480)I_Quit();
    }
#endif
    if (gamestate != GS_LEVEL) return;
    if(P_UseUZMovement() && stage==3){
        if(test_tic==60){
            if(abs(players[0].mo->momx)>FRACUNIT/2||abs(players[0].mo->momy)>FRACUNIT/2)I_Error("UZ movement did not slow after coasting");
            key(ev_keydown,' ');
        }
        if(test_tic==63){
            if(players[0].mo->z<=players[0].mo->floorz||players[0].mo->momz<=0)I_Error("Jump failed to leave floor");
            key(ev_keyup,' ');
        }
        if(test_tic==100){
            if(players[0].mo->z!=players[0].mo->floorz)I_Error("Jump failed to land");
            if(abs(players[0].mo->momx)>FRACUNIT/8||abs(players[0].mo->momy)>FRACUNIT/8)I_Error("UZ movement did not settle after landing");
            puts("UZ movement coast, jump and landing passed.");
        }
    }
#ifdef DOOM_RENDER3D
    if(getenv("DOOM_TEST_FIDGETS")&&(test_tic==204||test_tic==218||test_tic==285))I_Render3DScreenshot();
    if(getenv("DOOM_TEST_FIRING_LAYERS")&&(test_tic==383||test_tic==385||test_tic==389||test_tic==416))I_Render3DScreenshot();
    if(getenv("DOOM_TEST_PLASMA_RECOVERY")&&(test_tic==414||test_tic==417||test_tic==421||test_tic==427||test_tic==433))I_Render3DScreenshot();
    if(getenv("DOOM_TEST_HAND_BOUNDS")&&((test_tic>=192&&test_tic<=202&&test_tic%2==0)||(test_tic>=204&&test_tic<=215)))I_Render3DScreenshot();
    if(getenv("DOOM_TEST_LOOKDOWN")&&test_tic==360)I_Render3DScreenshot();
#endif
    if (stage == 0 && test_tic >= 5)
    {
        if(test_episode==5){
            const mapinfo_t *info=G_MapInfo(5,1);
            if(gameepisode!=5||!info||strcmp(info->title,"Baphomet's Demesne")||strcmp(info->sky,"SKY5")||strcmp(info->music,"D_E5M1"))I_Error("SIGIL episode/metadata not applied");
        }
        test_start=gametic;
        test_notices();
        test_map_sound_origins();
        test_fluid_monsters();
        test_overlap_escape();
        test_pursuit_guards();
        if(getenv("DOOM_TEST_ADAPTIVE")) testAdaptiveAI();
        test_aggressive_ai();
        test_advanced_tactics();
        test_projectile_pitch();
        test_fast_pistol();
        {
            int weapons=p_fluidweapons,monsters=p_fluidmonsters;
            p_fluidweapons=0;p_fluidmonsters=0;
            if(P_FluidWeaponsEnabled()||P_FluidEnabled())I_Error("Mod disable failed");
            p_fluidweapons=weapons;p_fluidmonsters=monsters;
#ifdef DOOM_RENDER3D
            extern void I_TestBundledModSettings(void);I_TestBundledModSettings();
            {extern void I_TestImpactOptions(void);I_TestImpactOptions();}

#endif
        }
        const char *requested=getenv("DOOM_TEST_WEAPON");
        if(requested) {
            test_weapon=atoi(requested);
            if(test_weapon<wp_fist||test_weapon>=NUMWEAPONS)I_Error("Invalid test weapon");
            test_ammo=weaponinfo[test_weapon].ammo;if(test_ammo==am_noammo)test_ammo=am_clip;
            players[0].weaponowned[test_weapon]=true;
            players[0].readyweapon=test_weapon;
            players[0].ammo[test_ammo]=50;
            P_SetupPsprites(&players[0]);
        }
#ifdef DOOM_RENDER3D
        if (!R_AcceleratedView || !R_MuzzleFlash) I_Error("Metal smoke test: GPU renderer or flash hook is inactive");
        I_Render3DToggleFlashlight(); /* Exercise beam/bounce during movement and firing. */
        I_Render3DLook(-80);
#endif
        renderer_flash=R_MuzzleFlash;R_MuzzleFlash=observe_flash;
        renderer_attack=R_WeaponAttack;R_WeaponAttack=observe_attack;
        key(ev_keydown, 'w'); stage = 1;
    }
    else if (stage == 1 && test_tic >= 20)
    {
#ifdef DOOM_RENDER3D
        if(getenv("DOOM_CAPTURE_FLASH_TEST")) I_Render3DScreenshot();
#endif
        key(ev_keyup, 'w');
        /* A map may put a weapon pickup in the walking fixture (SIGIL does).
         * Test the requested weapon, not the pickup's automatic switch. */
        players[0].readyweapon=test_weapon;players[0].pendingweapon=wp_nochange;
        P_SetPsprite(&players[0],ps_weapon,weaponinfo[test_weapon].readystate);
#ifdef DOOM_RENDER3D
        /* The handheld lamp now holsters the weapon. Put it away before
         * exercising gunfire; its input blocking has a dedicated fixture. */
        if(R_FlashlightPutAway)R_FlashlightPutAway();
#endif
        key(ev_keydown, KEY_RCTRL); stage = 2;
    }
    else if (stage == 2 && test_tic >= 35)
    {
        mobj_t *player=players[0].mo;
        if (!P_UseUZMovement() && (abs(player->momx) > FRACUNIT/8 || abs(player->momy) > FRACUNIT/8))
            I_Error("Smoke test: player still drifts after releasing movement");
        mobj_t *shooter=P_SpawnMobj(player->x,player->y,ONFLOORZ,MT_POSSESSED);
        key(ev_keyup, KEY_RCTRL);
#ifdef DOOM_RENDER3D
        I_Render3DToggleFlashlight(); /* Resume the beam after the firing check. */
#endif
        shooter->target=player;
        A_PosAttack(shooter);
        P_RemoveMobj(shooter);
        if(enemy_flashes!=1) I_Error("Smoke test: enemy shot did not notify flash renderer");
#ifdef DOOM_RENDER3D
        {extern void I_TestCombatPresentation(void);I_TestCombatPresentation();}
        /* Keep the projectile capture clear of the fixture shot's red pain tint. */
        players[0].damagecount=0;
        if(!getenv("DOOM_TEST_FIDGETS"))P_SpawnPlayerMissile(player,MT_BRUISERSHOT);
#endif
        stage = 3;
    }
#ifdef DOOM_RENDER3D
    else if (stage == 3 && test_tic >= 45 && !projectile_capture)
    {
        if(getenv("DOOM_CAPTURE_FLASH_TEST")) I_Render3DScreenshot();
        projectile_capture=1;
    }
#endif
    else if (stage == 3 && test_tic >= 140)
    {
#ifdef DOOM_RENDER3D
        I_Render3DToggleFlashlight(); /* Exercise the reflected-color fade-out. */
        I_Render3DLook(80);
#endif
        saved_ammo = players[0].ammo[test_ammo];
        saved_health = players[0].health;
        if(!player_attacks)I_Error("Smoke test: weapon attack never ran (weapon %d, pending %d, health %d, state %d, paused %d, menu %d, tick %d)",players[0].readyweapon,players[0].pendingweapon,players[0].health,players[0].psprites[0].state?(int)(players[0].psprites[0].state-states):-1,paused,menuactive,test_tic);
        if (test_weapon!=wp_fist&&test_weapon!=wp_chainsaw&&player_flashes == 0) I_Error("Smoke test: player shots did not notify flash renderer");
        if(M_CheckParm("-fluid-sounds") && !I_NamedSoundStarts()) I_Error("Smoke test: named Fluid Weapons sounds never started");
        if (test_weapon!=wp_fist&&test_weapon!=wp_chainsaw&&saved_ammo >= 50) I_Error("Smoke test: firing did not consume ammo");
        {
            mobj_t *reference=P_SpawnMobj(players[0].mo->x,players[0].mo->y,
                players[0].mo->z+100*FRACUNIT,MT_TROOP);
            reference->flags=MF_NOGRAVITY|MF_NOCLIP;
            reference->health=123456;reference->tics=-1;
            reference->target=players[0].mo;reference->tracer=players[0].mo;
        }
        P_NoticeWeapon(&players[0],wp_bfg);notice_count(N_WEAPON);
        sectors[0].rocketdoorhits=2;
        G_SaveGame(5, "Native smoke test"); stage = 4;
    }
    else if (stage == 4 && test_tic >= 150 && gameaction == ga_nothing)
    {
        FILE *file = fopen("doomsav5.dsg", "rb");
        if (!file) I_Error("Smoke test: save file was not created");
        fclose(file);
        players[0].ammo[test_ammo] = 1;
        sectors[0].rocketdoorhits=0;
        G_LoadGame("doomsav5.dsg"); stage = 5;
    }
    else if (stage == 5 && test_tic >= 165 && gameaction == ga_nothing)
    {
        if (players[0].ammo[test_ammo] != saved_ammo || players[0].health != saved_health)
            I_Error("Smoke test: saved player state was not restored");
        if(sectors[0].rocketdoorhits!=2)I_Error("Door damage lost through actual save/load");
        if (!players[0].mo) I_Error("Smoke test: player object was not restored");
        {
            thinker_t *thinker;int found=0;
            for(thinker=thinkercap.next;thinker!=&thinkercap;thinker=thinker->next)
                if(thinker->function.acp1==(actionf_p1)P_MobjThinker) {
                    mobj_t *actor=(mobj_t*)thinker;
                    if(actor->health==123456){
                        if(actor->target!=players[0].mo||actor->tracer!=players[0].mo)
                            I_Error("Smoke test: saved actor target/tracer references were lost");
                        ++found;P_RemoveMobj(actor);
                    }
                }
            if(found!=1)I_Error("Smoke test: actor reference fixture missing");
        }
        P_NoticeWeapon(&players[0],wp_bfg);
        if(notice_count(N_WEAPON))I_Error("Weapon discovery replayed after actual save/load");
        puts("Native gameplay, firing, save, and load passed.");
#ifdef DOOM_RENDER3D
        if(getenv("DOOM_TEST_FIDGETS")){
            R_SetViewSize(11,0);
            players[0].ammo[test_ammo]=200;
            players[0].readyweapon=test_weapon;players[0].pendingweapon=wp_nochange;
            P_SetupPsprites(&players[0]);stage=7;return;
        }
        I_Render3DToggleFlashlight(); /* Keep it on through load and level reset. */
        serial_before_change = r_levelserial;
        G_DeferedInitNew(sk_medium, test_episode, 2);
        stage = 6;
#else
        I_Quit();
#endif
    }
#ifdef DOOM_RENDER3D
    else if(stage==7&&test_tic>=190){
        if(getenv("DOOM_TEST_LOOKDOWN"))I_Render3DLook(10000);
        event_t aux={ev_mouse,2,0,0};players[0].ammo[test_ammo]=200;D_PostEvent(&aux);stage=8;
    }
    else if(stage==8&&test_tic>=235){
        event_t aux={ev_mouse,0,0,0};D_PostEvent(&aux);I_Render3DScreenshot();stage=9;
    }
    else if(stage==9&&test_tic>=260){key(ev_keydown,'r');stage=10;}
    else if(stage==10&&test_tic>=300){key(ev_keyup,'r');I_Render3DScreenshot();stage=11;}
    else if(stage==11&&test_tic>=380){
        if(players[0].ammo[test_ammo]!=200)I_Error("Fidget controls consumed ammo");
        key(ev_keydown,KEY_RCTRL);stage=12;
    }
    else if(stage==12&&test_tic>=410){key(ev_keyup,KEY_RCTRL);stage=13;}
    else if(stage==13&&test_tic>=450){
        if(test_weapon!=wp_fist&&test_weapon!=wp_chainsaw&&players[0].ammo[test_ammo]>=200)I_Error("Fidget blocked subsequent firing");
        puts("Right-click and R fidgets preserved ammo; subsequent firing passed.");
        if(getenv("DOOM_TEST_EXIT_NOTICES")){
            P_NoticeLevel();players[0].killcount=totalkills;players[0].secretcount=totalsecret;players[0].itemcount=totalitems;
            G_SecretExitLevel();stage=14;return;
        }
        serial_before_change=r_levelserial;G_DeferedInitNew(sk_medium,1,2);stage=6;
    }
    else if (stage == 6 && test_tic >= 190 && gameaction == ga_nothing)
    {
        if (gamemap != 2 || r_levelserial <= serial_before_change || !players[0].mo)
            I_Error("Metal smoke test: level change failed");
        puts("Metal level change passed.");
        I_Quit();
    }
#endif
}
#ifndef DOOM_TEST_REAL_STARTUP
int main(int argc, char **argv)
{
    if (argc < 2 || argc > 40) return 1;
    if (!SDL_Init(SDL_INIT_VIDEO)) return 1;
    FILE *config = fopen("smoke.cfg", "w");
    if (!config) return 1;
    fputs("key_up 119\nkey_fire 157\nsnd_channels 16\n", config);
    if(getenv("DOOM_TEST_FIDGETS"))fputs("screenblocks 11\n",config);
    fclose(config);
    char *args[64] = {"smoke", "-iwad", argv[1], "-warp", "1", "1",
        "-config", "smoke.cfg", "-nomonsters", "-nomusic"};
    int count=10;for(int i=2;i<argc;++i)args[count++]=argv[i];
    if(getenv("DOOM_TEST_WITH_MONSTERS"))args[8]="-devparm";
    myargc=count; myargv = args;
    if(getenv("DOOM_TEST_MUSIC"))args[9]="-opl";
    if(getenv("DOOM_TEST_EPISODE")){test_episode=atoi(getenv("DOOM_TEST_EPISODE"));args[4]=getenv("DOOM_TEST_EPISODE");}
    if(getenv("DOOM_TEST_MAP"))args[5]=getenv("DOOM_TEST_MAP");
    if(getenv("DOOM_TEST_MENU")){args[3]="-nomusic";args[4]="-nomusic";args[5]="-nomusic";}
    D_DoomMain();
    return 0;
}
#endif
