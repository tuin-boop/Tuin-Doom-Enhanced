#ifndef P_BOSSHEALTH_H
#define P_BOSSHEALTH_H
#ifdef __cplusplus
extern "C" {
#endif
#include "d_player.h"
extern int p_bossammo,p_bossphase;
int P_BossOwnsAttacks(const mobj_t *boss);
int P_BossSecondPhase(mobj_t *boss);
int P_BossEnraged(mobj_t *boss);
int P_BossStateTics(mobj_t *boss,statenum_t state,int tics);
int P_BossPhaseBusy(mobj_t *boss);
int P_BossBaronAttack(mobj_t *boss);
int P_BossSpiderAttack(mobj_t *boss);
void P_BossPhaseTick(void);
const char *P_BossPhaseWarning(void);
int P_BossHidden(const mobj_t *boss);
int P_BossSpecialCaco(const mobj_t *actor);
float P_BossActorScale(const mobj_t *actor);
int P_BossCacoAttack(mobj_t *actor);
void P_BossHealthHit(mobj_t *target,mobj_t *source,int damage);
int P_BossAmmoBudget(const player_t *player,int type);
int P_BossEncounterBudget(const player_t *player,int type);
int P_BossHealthView(int *current,int *maximum,const char **name);
int P_BossHealthBar(int index,int *current,int *maximum);
int P_BossHealthSave(unsigned char *data);
int P_BossHealthLoad(const unsigned char *data,int length);
void P_BossHealthRewindState(void);
#ifdef __cplusplus
}
#endif
#endif
