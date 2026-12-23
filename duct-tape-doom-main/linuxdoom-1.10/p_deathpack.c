/* Local netmode inventory drops. No actor-layout or base-save changes. */
#include <string.h>
#include "doomstat.h"
#include "g_game.h"
#include "p_local.h"
#include "p_tick.h"
#include "p_rewind.h"
#include "p_deathpack.h"
#include "r_state.h"
#include "s_sound.h"
#include "sounds.h"
extern int arcade_active;
extern void P_UpdateChaingunAmmo(player_t *player);
#define PACK_LIMIT 128
/* Weapons, ammo, original backpack capacity, and surviving armour. Keys remain
   on the respawned player; health and temporary powers are not equipment. */
typedef struct {mobj_t *actor;int weapons,ammo[NUMAMMO],backpack,armor,type;} deathpack_t;
static deathpack_t packs[PACK_LIMIT];
static unsigned serial=~0u;
static void syncLevel(void){if(serial!=r_levelserial){serial=r_levelserial;memset(packs,0,sizeof(packs));}}
static deathpack_t *find(const mobj_t *actor){if(!actor||actor->type!=MT_MISC24)return NULL;syncLevel();for(int i=0;i<PACK_LIMIT;++i)if(packs[i].actor==actor&&actor)return &packs[i];return NULL;}
int P_IsDeathPack(const mobj_t *actor){return find(actor)!=NULL;}
void P_DeathPackRemove(mobj_t *actor){deathpack_t *p=find(actor);if(p)memset(p,0,sizeof(*p));}
void P_DropDeathPack(player_t *player){
 if(!g_localrespawn||netgame||demoplayback||demorecording||arcade_active||!player||!player->mo)return;
 syncLevel();int slot=-1;for(int i=0;i<PACK_LIMIT;++i)if(!packs[i].actor){slot=i;break;}
 /* Bound abandoned drops without changing normal pickups. */
 if(slot<0){for(thinker_t *t=thinkercap.next;t!=&thinkercap;t=t->next)if(t->function.acp1==(actionf_p1)P_MobjThinker){deathpack_t *old=find((mobj_t*)t);if(old){slot=(int)(old-packs);P_RemoveMobj(old->actor);break;}}}
 deathpack_t *p=&packs[slot];memset(p,0,sizeof(*p));
 for(int i=0;i<NUMWEAPONS;++i)if(player->weaponowned[i])p->weapons|=1<<i;
 for(int i=0;i<NUMAMMO;++i)p->ammo[i]=player->ammo[i];
 p->backpack=player->backpack;p->armor=player->armorpoints;p->type=player->armortype;
 mobj_t *body=player->mo;
 p->actor=P_SpawnMobj(body->x,body->y,body->z,MT_MISC24);
 p->actor->flags=(p->actor->flags|MF_DROPPED)&~MF_COUNTITEM;
 p->actor->angle=body->angle;p->actor->momz=2*FRACUNIT;
}
int P_TouchDeathPack(mobj_t *actor,player_t *player){
 deathpack_t *p=find(actor);if(!p)return 0;
 if(!player||player->health<=0)return 1;
 int changed=0;
 if(p->backpack){if(!player->backpack){for(int i=0;i<NUMAMMO;++i)player->maxammo[i]*=2;player->backpack=true;changed=1;}p->backpack=0;}
 P_UpdateChaingunAmmo(player);
 for(int i=0;i<NUMWEAPONS;++i)if(p->weapons&(1<<i)){if(!player->weaponowned[i]){player->weaponowned[i]=true;changed=1;}}p->weapons=0;
 for(int i=0;i<NUMAMMO;++i){int space=player->maxammo[i]-player->ammo[i],take=p->ammo[i]<space?p->ammo[i]:space;
  if(take>0){player->ammo[i]+=take;p->ammo[i]-=take;changed=1;}}
 if(p->armor>player->armorpoints){player->armorpoints=p->armor;player->armortype=p->type;changed=1;}p->armor=p->type=0;
 int left=0;for(int i=0;i<NUMAMMO;++i)left|=p->ammo[i];
 if(changed){player->message="Recovered your backpack!";player->bonuscount+=6;if(player==&players[consoleplayer])S_StartSound(NULL,sfx_itemup);}
 if(!left)P_RemoveMobj(actor);
 return 1;
}
static int actorIndex(mobj_t *actor){int index=0;for(thinker_t *t=thinkercap.next;t!=&thinkercap;t=t->next)if(t->function.acp1==(actionf_p1)P_MobjThinker){if((mobj_t*)t==actor)return index;++index;}return -1;}
static mobj_t *actorAt(int index){if(index<0)return NULL;for(thinker_t *t=thinkercap.next;t!=&thinkercap;t=t->next)if(t->function.acp1==(actionf_p1)P_MobjThinker){if(!index--)return (mobj_t*)t;}return NULL;}
/* Fixed-size optional trailer, before boss/arena trailers. Missing on old saves. */
#define PACK_WORDS (1+PACK_LIMIT*(NUMAMMO+5))
#define PACK_BYTES (PACK_WORDS*4+4)
int P_DeathPackSave(unsigned char *data){syncLevel();if(data){int words[PACK_WORDS]={0};words[0]=g_localrespawn;
 for(int i=0;i<PACK_LIMIT;++i){deathpack_t *p=&packs[i];int *w=words+1+i*(NUMAMMO+5);w[0]=p->actor?actorIndex(p->actor):-1;w[1]=p->weapons;for(int a=0;a<NUMAMMO;++a)w[2+a]=p->ammo[a];w[NUMAMMO+2]=p->backpack;w[NUMAMMO+3]=p->armor;w[NUMAMMO+4]=p->type;}
 memcpy(data,words,sizeof(words));memcpy(data+sizeof(words),"DPK1",4);}return PACK_BYTES;}
int P_DeathPackLoad(const unsigned char *data,int length){serial=r_levelserial;memset(packs,0,sizeof(packs));g_localrespawn=0;
 if(length<PACK_BYTES||memcmp(data+length-4,"DPK1",4))return 0;
 int words[PACK_WORDS];memcpy(words,data+length-PACK_BYTES,sizeof(words));g_localrespawn=words[0]==1;
 for(int i=0;i<PACK_LIMIT;++i){int *w=words+1+i*(NUMAMMO+5);mobj_t *m=actorAt(w[0]);if(!m||m->type!=MT_MISC24||!(m->flags&MF_DROPPED))continue;
  int valid=w[1]>=0&&w[1]<(1<<NUMWEAPONS)&&w[NUMAMMO+2]>=0&&w[NUMAMMO+2]<=1&&w[NUMAMMO+3]>=0&&w[NUMAMMO+3]<=1000000&&w[NUMAMMO+4]>=0&&w[NUMAMMO+4]<=2;
  for(int a=0;a<NUMAMMO;++a)if(w[2+a]<0||w[2+a]>1000000)valid=0;if(!valid)continue;
  deathpack_t *p=&packs[i];p->actor=m;p->weapons=w[1];for(int a=0;a<NUMAMMO;++a)p->ammo[a]=w[2+a];p->backpack=w[NUMAMMO+2];p->armor=w[NUMAMMO+3];p->type=w[NUMAMMO+4];}
 return PACK_BYTES;
}
void P_DeathPackRewindState(void){syncLevel();REWIND_STATE(serial);REWIND_STATE(packs);}
