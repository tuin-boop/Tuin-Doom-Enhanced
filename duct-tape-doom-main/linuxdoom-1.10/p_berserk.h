#ifndef DOOM_TIMED_BERSERK_H
#define DOOM_TIMED_BERSERK_H
#ifdef __cplusplus
extern "C" {
#endif
#include "d_player.h"
extern int p_timedberserk;
int P_TimedBerserkEnabled(void);
int P_TimedBerserkActive(const player_t *player);
/* Negative strength encodes remaining ticks. Existing saves, rewind and replay
   already preserve powers[], without changing the player or disk layout. */
#define TIMED_BERSERK_TICS (30*TICRATE)
#ifdef __cplusplus
}
#endif
#endif
