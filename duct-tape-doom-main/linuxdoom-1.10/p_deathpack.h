#ifndef P_DEATHPACK_H
#define P_DEATHPACK_H
#include "d_player.h"
#ifdef __cplusplus
extern "C" {
#endif
int P_IsDeathPack(const mobj_t *actor);
void P_DropDeathPack(player_t *player);
int P_TouchDeathPack(mobj_t *actor,player_t *player);
void P_DeathPackRemove(mobj_t *actor);
int P_DeathPackSave(unsigned char *data);
int P_DeathPackLoad(const unsigned char *data,int length);
void P_DeathPackRewindState(void);
#ifdef __cplusplus
}
#endif
#endif
