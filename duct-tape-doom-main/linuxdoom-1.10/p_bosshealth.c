/* Opt-in encounter health. Actor/save layouts are unchanged. */
#include <stdint.h>
#include <string.h>
#include "doomstat.h"
#include "p_local.h"
#include "p_tick.h"
#include "p_arena.h"
#include "p_rewind.h"
#include "p_bosshealth.h"
#include "r_state.h"
#include "r_main.h"
#include "s_sound.h"
#include "sounds.h"
extern int arcade_active;
int p_bossammo=0,p_bossphase=0;
static struct {mobj_t *boss;int kind,warning,remaining,cooldown;unsigned rng;} phase;
static void resetPhase(void){memset(&phase,0,sizeof(phase));phase.rng=0x516a37u;}
static unsigned serial=~0u;
static int active=0,maximum=0,baronCount=0;
static mobj_t *barons[2];
static int baronMax[2];
static struct {mobj_t *spider,*minions[3];int done,hidden,count,flags,retry;fixed_t x,y,z;angle_t angle;} quarter;
static void resetQuarter(void){memset(&quarter,0,sizeof(quarter));}
static void syncLevel(void){if(serial!=r_levelserial){serial=r_levelserial;active=maximum=baronCount=0;memset(barons,0,sizeof(barons));memset(baronMax,0,sizeof(baronMax));resetPhase();resetQuarter();}}
static int encounter(void){
 if(gamemode==commercial||gamemap!=8)return -1;
 if(gameepisode==1)return MT_BRUISER;
 if(gameepisode==2)return MT_CYBORG;
 if(gameepisode==3||gameepisode==4)return MT_SPIDER;
 return -1;
}
static int member(const mobj_t *m,int type){return m->type==type&&!(m->flags&(MF_ARENA|MF_ARENAOLD));}
static int ammo(int n){return n<0?0:n>1000000?1000000:n;}
static int64_t damageUnits(const player_t *p,int type){
 /* Quarter damage units retain plasma's 22.5 mean. Each shared ammo pool
    uses its best owned weapon, never both weapons at once. Rockets respect
    boss splash immunity. BFG uses direct damage plus its 40 spray rays. */
 int64_t q=0;int shells=ammo(p->ammo[am_shell]),cells=ammo(p->ammo[am_cell]);
 if(p->weaponowned[wp_pistol]||p->weaponowned[wp_chaingun])q+=(int64_t)ammo(p->ammo[am_clip])*40;
 if(p->weaponowned[wp_supershotgun]){q+=(int64_t)(shells/2)*800;shells%=2;}
 if(p->weaponowned[wp_shotgun])q+=(int64_t)shells*280;
 if(p->weaponowned[wp_missile])q+=(int64_t)ammo(p->ammo[am_misl])*(type==MT_BRUISER?872:360);
 if(p->weaponowned[wp_bfg]){q+=(int64_t)(cells/40)*12600;cells%=40;}
 if(p->weaponowned[wp_plasma])q+=(int64_t)cells*90;
 return q;
}
static int weightedDamage(int64_t q){q=(q+200)/400;return q>10000000?10000000:(int)q;}
static int damageBudget(const player_t *p,int type,int percent){
 return weightedDamage(damageUnits(p,type)*percent);
}
int P_BossAmmoBudget(const player_t *p,int type){return damageBudget(p,type,40);}
extern int clipammo[NUMAMMO];
static void addPickupAmmo(player_t *supply,int type,int clips){
 int amount=clips?clipammo[type]*clips:clipammo[type]/2;
 if(gameskill==sk_baby||gameskill==sk_nightmare)amount*=2;
 supply->ammo[type]=ammo(ammo(supply->ammo[type])+amount);
}
static player_t mapSupply(const player_t *p){
 player_t supply=*p;
 for(thinker_t *t=thinkercap.next;t!=&thinkercap;t=t->next){
  if(t->function.acp1!=(actionf_p1)P_MobjThinker)continue;
  const mobj_t *m=(const mobj_t*)t;if(!(m->flags&MF_SPECIAL))continue;
  int weapon=-1;
  switch(m->sprite){
   case SPR_CLIP:addPickupAmmo(&supply,am_clip,(m->flags&MF_DROPPED)?0:1);break;
   case SPR_AMMO:addPickupAmmo(&supply,am_clip,5);break;
   case SPR_SHEL:addPickupAmmo(&supply,am_shell,1);break;
   case SPR_SBOX:addPickupAmmo(&supply,am_shell,5);break;
   case SPR_ROCK:addPickupAmmo(&supply,am_misl,1);break;
   case SPR_BROK:addPickupAmmo(&supply,am_misl,5);break;
   case SPR_CELL:addPickupAmmo(&supply,am_cell,1);break;
   case SPR_CELP:addPickupAmmo(&supply,am_cell,5);break;
   case SPR_BPAK:for(int a=0;a<NUMAMMO;++a)addPickupAmmo(&supply,a,1);break;
   case SPR_MGUN:weapon=wp_chaingun;break;
   case SPR_SHOT:weapon=wp_shotgun;break;
   case SPR_SGN2:weapon=wp_supershotgun;break;
   case SPR_LAUN:weapon=wp_missile;break;
   case SPR_PLAS:weapon=wp_plasma;break;
   case SPR_BFUG:weapon=wp_bfg;break;
   default:break;
  }
  if(weapon>=0){supply.weaponowned[weapon]=true;addPickupAmmo(&supply,weaponinfo[weapon].ammo,(m->flags&MF_DROPPED)?1:2);}
 }
 return supply;
}
static int mapBudget(const player_t *p,int type,int percent){player_t supply=mapSupply(p);return damageBudget(&supply,type,percent);}
static int weightedMapBudget(const player_t *p,int type){
 player_t map=mapSupply(p),carried=*p;
 // Both pools can use weapons owned now or waiting on the map. Ammo itself
 // stays in its own pool, with one final rounding after applying both rates.
 memcpy(carried.weaponowned,map.weaponowned,sizeof(carried.weaponowned));
 for(int a=0;a<NUMAMMO;++a)map.ammo[a]=ammo(map.ammo[a]-ammo(p->ammo[a]));
 return weightedDamage(damageUnits(&carried,type)*40+damageUnits(&map,type)*25);
}
int P_BossEncounterBudget(const player_t *p,int type){return damageBudget(p,type,40);}
void P_BossHealthHit(mobj_t *target,mobj_t *source,int damage){
 syncLevel();
 int type=encounter();
 if(active||type<0||damage<=0||!source||!source->player||target->health<=0||!member(target,type)||netgame||demoplayback||demorecording||arcade_active)return;
 int count=0,total=0;int64_t base=0;
 for(thinker_t *t=thinkercap.next;t!=&thinkercap;t=t->next)if(t->function.acp1==(actionf_p1)P_MobjThinker){
  mobj_t *m=(mobj_t*)t;if(member(m,type)&&m->health>0){++count;total+=m->health;base+=m->info->spawnhealth;}}
 if(!count)return;
 if(p_bossammo){
  /* Clean runs retain modes 1..4. Live mode 5 adds a 40% carried-ammo bonus to base HP. */
  total=p_bossammo==1?damageBudget(source->player,type,85):p_bossammo==2?mapBudget(source->player,type,75):p_bossammo==3?mapBudget(source->player,type,40):p_bossammo==4?weightedMapBudget(source->player,type):P_BossEncounterBudget(source->player,type);
  if(p_bossammo>=5){base+=total;total=base>10000000?10000000:(int)base;}
  if(total<count)total=count;
  int index=0;
  for(thinker_t *t=thinkercap.next;t!=&thinkercap;t=t->next)if(t->function.acp1==(actionf_p1)P_MobjThinker){
   mobj_t *m=(mobj_t*)t;if(member(m,type)&&m->health>0){m->health=total/count+(index<total%count);++index;}}
 }
 if(type==MT_BRUISER)for(thinker_t *t=thinkercap.next;t!=&thinkercap&&baronCount<2;t=t->next)if(t->function.acp1==(actionf_p1)P_MobjThinker){
  mobj_t *m=(mobj_t*)t;if(member(m,type)&&m->health>0){barons[baronCount]=m;baronMax[baronCount++]=m->health;}}
 maximum=total;active=1;
}
int P_BossHealthView(int *current,int *top,const char **name){
 syncLevel();int type=encounter();if(!active||type<0||maximum<=0)return 0;
 int total=0;
 for(thinker_t *t=thinkercap.next;t!=&thinkercap;t=t->next)if(t->function.acp1==(actionf_p1)P_MobjThinker){
  mobj_t *m=(mobj_t*)t;if(member(m,type)&&m->health>0)total+=m->health;}
 if(total<=0)return 0;
 *current=total;*top=maximum;
 *name=type==MT_BRUISER?"BRUISER BROTHERS":type==MT_CYBORG?"THE CYBERDEMON":"THE SPIDER MASTERMIND";
 return 1;
}
int P_BossHealthBar(int index,int *current,int *top){
 const char *name;int group,limit;
 if(!P_BossHealthView(&group,&limit,&name)||index<0)return 0;
 if(encounter()!=MT_BRUISER){if(index)return 0;*current=group;*top=limit;return 1;}
 if(index>=baronCount||baronMax[index]<=0)return 0;
 *current=0;*top=baronMax[index];
 for(thinker_t *t=thinkercap.next;t!=&thinkercap;t=t->next)if(t->function.acp1==(actionf_p1)P_MobjThinker&&(mobj_t*)t==barons[index]){
  if(member((mobj_t*)t,MT_BRUISER)&&((mobj_t*)t)->health>0)*current=((mobj_t*)t)->health;break;}
 return 1;
}
// Reserve the entire encounter, including the time before the first hit.
// A long adaptive wind-up must never cross the scripted phase transition.
int P_BossOwnsAttacks(const mobj_t *boss){
 return P_BossSpecialCaco(boss) || (p_bossphase && member(boss,encounter()));
}
int P_BossSecondPhase(mobj_t *boss){
 syncLevel();
 if(!p_bossphase||!active||!boss||boss->health<=0||netgame||demoplayback||demorecording||arcade_active||!member(boss,encounter()))return 0;
 int top=maximum;
 if(boss->type==MT_BRUISER){top=0;for(int i=0;i<baronCount;++i)if(barons[i]==boss)top=baronMax[i];}
 return top>0&&(int64_t)boss->health*2<=top;
}
int P_BossEnraged(mobj_t *boss){
 if(!P_BossSecondPhase(boss))return 0;
 return boss->type==MT_CYBORG||(boss->type==MT_SPIDER&&quarter.spider==boss&&quarter.done==2&&!quarter.hidden);
}
int P_BossStateTics(mobj_t *boss,statenum_t state,int tics){
 /* Speed the living chase/attack cycle, leaving pain, death and the explicit
    special-attack warning/barrage timers alone. Round to native whole ticks. */
 if(tics<=1||!P_BossEnraged(boss))return tics;
 /* The two four-tick firing frames alternate 3/2 ticks, keeping the full
    Spider firing loop at six ticks instead of nine (exactly 1.5x). */
 if(boss->type==MT_SPIDER&&state==S_SPID_ATK3)return tics*2/3;
 if((boss->type==MT_CYBORG&&state>=S_CYBER_RUN1&&state<=S_CYBER_ATK6)||
    (boss->type==MT_SPIDER&&state>=S_SPID_RUN1&&state<=S_SPID_ATK4))return (tics*2+1)/3;
 return tics;
}
int P_BossPhaseBusy(mobj_t *boss){return P_BossSecondPhase(boss)&&phase.boss==boss&&(phase.warning>0||phase.remaining>0);}
static unsigned phaseRandom(unsigned limit){phase.rng=phase.rng*1664525u+1013904223u;return limit?phase.rng%limit:0;}
static mobj_t *phasePlayer(void){mobj_t *p=players[consoleplayer].mo;return p&&p->health>0?p:NULL;}
static void phaseMissile(mobj_t *boss,mobj_t *target,int type,int degrees){
 if(!target)return;
 mobj_t *shot=P_SpawnMobj(boss->x,boss->y,boss->z+32*FRACUNIT,type);
 shot->target=boss;
 shot->angle=R_PointToAngle2(boss->x,boss->y,target->x,target->y)+(angle_t)((int64_t)degrees*4294967296LL/360);
 int angle=shot->angle>>ANGLETOFINESHIFT;
 shot->momx=FixedMul(shot->info->speed,finecosine[angle]);shot->momy=FixedMul(shot->info->speed,finesine[angle]);
 int distance=P_AproxDistance(target->x-boss->x,target->y-boss->y)/shot->info->speed;if(distance<1)distance=1;
 shot->momz=(target->z-boss->z)/distance;
 if(shot->info->seesound)S_StartSound(shot,shot->info->seesound);
 if(R_MuzzleFlash)R_MuzzleFlash(boss,type==MT_ROCKET?wp_missile:type==MT_BFG?wp_bfg:wp_plasma,type);
 P_MonsterBarrelShot(shot,target,0);
 if(shot->flags&MF_MISSILE)P_CheckMissileSpawn(shot);
}
int P_BossHidden(const mobj_t *boss){return serial==r_levelserial&&quarter.hidden&&quarter.spider==boss;}
int P_BossSpecialCaco(const mobj_t *actor){
 if(serial!=r_levelserial||!actor||actor->type!=MT_HEAD||actor->radius!=(fixed_t)((int64_t)mobjinfo[MT_HEAD].radius*13/10))return 0;
 for(int i=0;i<quarter.count;++i)if(quarter.minions[i]==actor)return 1;return 0;
}
float P_BossActorScale(const mobj_t *actor){return P_BossSpecialCaco(actor)?1.3f:1.f;}
int P_BossCacoAttack(mobj_t *actor){
 if(!p_bossphase||!P_BossSpecialCaco(actor)||actor->health<=0||netgame||demoplayback||demorecording||arcade_active)return 0;
 mobj_t *target=phasePlayer();for(int n=-1;n<=1;++n)phaseMissile(actor,target,MT_HEADSHOT,n*7);return 1;
}
static int linkedActor(mobj_t *m){for(thinker_t *t=thinkercap.next;t!=&thinkercap;t=t->next)if(t->function.acp1==(actionf_p1)P_MobjThinker&&(mobj_t*)t==m)return 1;return 0;}
static void spiderVanish(mobj_t *boss){
 quarter.done=quarter.hidden=1;quarter.spider=boss;quarter.flags=boss->flags;quarter.x=boss->x;quarter.y=boss->y;quarter.z=boss->z;quarter.angle=boss->angle;
 P_UnsetThingPosition(boss);boss->flags=(boss->flags|MF_NOSECTOR|MF_NOBLOCKMAP)&~(MF_SHOOTABLE|MF_SOLID);boss->momx=boss->momy=boss->momz=0;P_SetThingPosition(boss);
 P_SpawnMobj(boss->x,boss->y,boss->z,MT_TFOG);S_StartSound(NULL,sfx_telept);resetPhase();
}
static int spawnGuardian(void){
 mobj_t *player=phasePlayer();if(!player)return 0;
 const int rings[]={96,160,256,384,512,768};
 for(int origin=0;origin<2;++origin)for(int ring=0;ring<6;++ring)for(int n=0;n<12;++n){
  angle_t angle=quarter.angle+(angle_t)((uint64_t)n*4294967296ULL/12);int fine=angle>>ANGLETOFINESHIFT;
  fixed_t x=(origin?player->x:quarter.x)+FixedMul(rings[ring]*FRACUNIT,finecosine[fine]);
  fixed_t y=(origin?player->y:quarter.y)+FixedMul(rings[ring]*FRACUNIT,finesine[fine]);
  if(P_AproxDistance(x-player->x,y-player->y)<128*FRACUNIT)continue;
  sector_t *sector=R_PointInSubsector(x,y)->sector;
  fixed_t height=(fixed_t)((int64_t)mobjinfo[MT_HEAD].height*13/10);
  if(sector->ceilingheight-sector->floorheight<height)continue;
  mobj_t *m=P_SpawnMobj(x,y,sector->floorheight,MT_HEAD);
  m->radius=(fixed_t)((int64_t)m->radius*13/10);m->height=height;m->health=mobjinfo[MT_HEAD].spawnhealth*4;
  if(!P_CheckPosition(m,x,y)||tmceilingz-tmfloorz<height||!P_CheckSight(m,player)){P_RemoveMobj(m);continue;}
  m->z=m->floorz=tmfloorz;m->ceilingz=tmceilingz;m->target=player;m->reactiontime=TICRATE/2;
  quarter.minions[quarter.count++]=m;++totalkills;
  P_SetMobjState(m,m->info->seestate);P_SpawnMobj(m->x,m->y,m->z,MT_TFOG);S_StartSound(m,sfx_telept);return 1;
 }
 return 0;
}
static int returnSpider(void){
 mobj_t *boss=quarter.spider;if(!linkedActor(boss)){quarter.hidden=0;return 1;}
 int hiddenFlags=boss->flags;boss->flags=quarter.flags;
 if(!P_CheckPosition(boss,quarter.x,quarter.y)||tmceilingz-quarter.z<boss->height){boss->flags=hiddenFlags;return 0;}
 // The hidden actor has no sector/block links; relink only after the fit succeeds.
 boss->flags=hiddenFlags;P_UnsetThingPosition(boss);boss->flags=quarter.flags;boss->x=quarter.x;boss->y=quarter.y;boss->z=quarter.z;boss->angle=quarter.angle;
 boss->floorz=tmfloorz;boss->ceilingz=tmceilingz;boss->momx=boss->momy=boss->momz=0;P_SetThingPosition(boss);
 statenum_t state=boss->info->seestate;boss->state=&states[state];boss->sprite=states[state].sprite;boss->frame=states[state].frame;boss->tics=states[state].tics;
 quarter.hidden=0;P_SpawnMobj(boss->x,boss->y,boss->z,MT_TFOG);S_StartSound(NULL,sfx_telept);return 1;
}
static void guardiansTick(void){
 int live=0;
 for(int i=0;i<quarter.count;++i){mobj_t *m=quarter.minions[i];if(!linkedActor(m))continue;
  if(m->health>0){if(!p_bossphase||netgame||demoplayback||demorecording||arcade_active){P_RemoveMobj(m);if(totalkills>0)--totalkills;}else ++live;}
  else m->flags&=~MF_SOLID;
 }
 if(!p_bossphase||netgame||demoplayback||demorecording||arcade_active){returnSpider();return;}
 if(quarter.count<3){if(quarter.retry>0)--quarter.retry;else {while(quarter.count<3&&spawnGuardian()){}quarter.retry=TICRATE;}return;}
 if(!live&&returnSpider())quarter.done=2;
}
int P_BossBaronAttack(mobj_t *boss){
 if(!P_BossSecondPhase(boss)||boss->type!=MT_BRUISER)return 0;
 mobj_t *target=phasePlayer();if(!target)return 1;
 for(int n=-1;n<=1;++n)phaseMissile(boss,target,MT_BRUISERSHOT,n*7);return 1;
}
int P_BossSpiderAttack(mobj_t *boss){
 if(!P_BossSecondPhase(boss)||boss->type!=MT_SPIDER)return 0;
 if(P_BossPhaseBusy(boss))return 1;
 mobj_t *target=phasePlayer();if(!target)return 1;
 phaseMissile(boss,target,MT_PLASMA,0);
 for(int n=0;n<2;++n)phaseMissile(boss,target,MT_PLASMA,(int)phaseRandom(25)-12);
 return 1;
}
const char *P_BossPhaseWarning(void){
 if(quarter.hidden){int live=0;for(int i=0;i<quarter.count;++i)if(linkedActor(quarter.minions[i])&&quarter.minions[i]->health>0)++live;
  if(!p_bossphase||(!live&&quarter.count==3))return "SPIDER RETURNING";
  return quarter.count<3?"SUMMONING CACODEMONS":"DEFEAT THE CACODEMONS";}
 if(!p_bossphase||!phase.warning||netgame||demoplayback||demorecording||arcade_active)return NULL;
 return phase.kind==1?"ROCKET BARRAGE":"BFG CHARGING";
}
void P_BossPhaseTick(void){
 syncLevel();mobj_t *boss=NULL;
 if(quarter.hidden){guardiansTick();return;}
 if(p_bossphase&&active&&!netgame&&!demoplayback&&!demorecording&&!arcade_active)
  for(thinker_t *t=thinkercap.next;t!=&thinkercap;t=t->next)if(t->function.acp1==(actionf_p1)P_MobjThinker){
   mobj_t *m=(mobj_t*)t;if((m->type==MT_CYBORG||m->type==MT_SPIDER)&&P_BossSecondPhase(m)){boss=m;break;}}
 if(!boss||!phasePlayer()){resetPhase();return;}
 if(boss->type==MT_SPIDER&&!quarter.done&&(int64_t)boss->health*4<=maximum){spiderVanish(boss);guardiansTick();return;}
 if(phase.boss!=boss){resetPhase();phase.boss=boss;phase.kind=boss->type==MT_CYBORG?1:2;phase.cooldown=3*TICRATE+(int)phaseRandom(2*TICRATE);}
 mobj_t *target=phasePlayer();
 if(phase.warning>0){
  boss->target=target;boss->momx=boss->momy=0;
  if(!--phase.warning){
   if(phase.kind==1)phase.remaining=5*TICRATE;
   else {phase.cooldown=10*TICRATE+(int)phaseRandom(6*TICRATE);S_StartSound(boss,sfx_bfg);phaseMissile(boss,target,MT_BFG,0);}
  }
  return;
 }
 if(phase.remaining>0){
  boss->target=target;boss->momx=boss->momy=0;
  if((5*TICRATE-phase.remaining)%10==0){for(int n=-1;n<=1;++n)phaseMissile(boss,target,MT_ROCKET,n*7);P_SetMobjState(boss,S_CYBER_ATK2);boss->tics=10;}
  if(!--phase.remaining)phase.cooldown=10*TICRATE+(int)phaseRandom(6*TICRATE);
  return;
 }
 if(phase.cooldown>0){--phase.cooldown;return;}
 if(!P_CheckSight(boss,target)){phase.cooldown=TICRATE;return;}
 phase.warning=phase.kind==1?TICRATE:TICRATE*3/2;
 boss->target=target;boss->momx=boss->momy=0;
 S_StartSound(NULL,phase.kind==1?sfx_cybsit:boss->info->seesound);
}
static int actorIndex(mobj_t *actor){int index=0;
 for(thinker_t *t=thinkercap.next;t!=&thinkercap;t=t->next)if(t->function.acp1==(actionf_p1)P_MobjThinker){if((mobj_t*)t==actor)return index;++index;}return -1;}
static mobj_t *actorAt(int index){if(index<0)return NULL;
 for(thinker_t *t=thinkercap.next;t!=&thinkercap;t=t->next)if(t->function.acp1==(actionf_p1)P_MobjThinker){if(!index--)return (mobj_t*)t;}return NULL;}
int P_BossHealthSave(unsigned char *data){
 syncLevel();if(data){int state[29]={gameepisode,gamemap,active,maximum,baronCount,actorIndex(barons[0]),baronMax[0],actorIndex(barons[1]),baronMax[1],actorIndex(phase.boss),phase.kind,phase.warning,phase.remaining,phase.cooldown,(int)phase.rng,
 quarter.done,quarter.hidden,quarter.count,quarter.flags,quarter.x,quarter.y,quarter.z,(int)quarter.angle,actorIndex(quarter.spider),actorIndex(quarter.minions[0]),actorIndex(quarter.minions[1]),actorIndex(quarter.minions[2]),quarter.retry,totalkills};memcpy(data,"BHP4",4);memcpy(data+4,state,sizeof(state));}return 120;
}
int P_BossHealthLoad(const unsigned char *data,int length){
 serial=r_levelserial;active=maximum=baronCount=0;memset(barons,0,sizeof(barons));memset(baronMax,0,sizeof(baronMax));
 resetPhase();resetQuarter();
 int state[29]={0},size=0;
 if(length>=120&&!memcmp(data+length-120,"BHP4",4)){size=120;memcpy(state,data+length-116,116);}
 else if(length>=64&&!memcmp(data+length-64,"BHP3",4)){size=64;memcpy(state,data+length-60,60);}
 else if(length>=40&&!memcmp(data+length-40,"BHP2",4)){size=40;memcpy(state,data+length-36,36);}
 else if(length>=20&&!memcmp(data+length-20,"BHP1",4)){size=20;memcpy(state,data+length-16,16);}
 else return 0;
 if(state[0]!=gameepisode||state[1]!=gamemap||(state[2]!=0&&state[2]!=1)||state[3]<0||state[3]>10000000)return size;
 active=state[2];maximum=state[3];
 if(encounter()==MT_BRUISER&&active){
  if(size>=40&&state[4]>=0&&state[4]<=2){baronCount=state[4];for(int i=0;i<baronCount;++i){barons[i]=actorAt(state[5+i*2]);baronMax[i]=state[6+i*2]>0&&state[6+i*2]<=maximum?state[6+i*2]:0;}}
  else for(thinker_t *t=thinkercap.next;t!=&thinkercap&&baronCount<2;t=t->next)if(t->function.acp1==(actionf_p1)P_MobjThinker&&member((mobj_t*)t,MT_BRUISER)){
   barons[baronCount]=(mobj_t*)t;baronMax[baronCount]=maximum/2+(baronCount<maximum%2);++baronCount;}
 }
 if(size>=64&&state[10]>=0&&state[10]<=2&&state[11]>=0&&state[11]<=2*TICRATE&&state[12]>=0&&state[12]<=5*TICRATE&&state[13]>=0&&state[13]<=20*TICRATE){
  phase.boss=actorAt(state[9]);phase.kind=state[10];phase.warning=state[11];phase.remaining=state[12];phase.cooldown=state[13];phase.rng=(unsigned)state[14];}
 if(size==120&&state[15]>=0&&state[15]<=2&&(state[16]==0||state[16]==1)&&state[17]>=0&&state[17]<=3&&state[27]>=0&&state[27]<=TICRATE){
  quarter.done=state[15];quarter.hidden=state[16];quarter.count=state[17];quarter.flags=state[18];quarter.x=state[19];quarter.y=state[20];quarter.z=state[21];quarter.angle=(angle_t)state[22];quarter.spider=actorAt(state[23]);
  for(int i=0;i<3;++i)quarter.minions[i]=actorAt(state[24+i]);quarter.retry=state[27];if(state[28]>=0&&state[28]<1000000)totalkills=state[28];}
 return size;
}
void P_BossHealthRewindState(void){syncLevel();REWIND_STATE(serial);REWIND_STATE(active);REWIND_STATE(maximum);REWIND_STATE(baronCount);REWIND_STATE(barons);REWIND_STATE(baronMax);REWIND_STATE(phase);REWIND_STATE(quarter);}
