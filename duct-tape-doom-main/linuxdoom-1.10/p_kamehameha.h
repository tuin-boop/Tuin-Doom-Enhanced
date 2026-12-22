#ifndef DOOM_P_KAMEHAMEHA_H
#define DOOM_P_KAMEHAMEHA_H
#include "d_player.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
 int phase,charge,timer,total,pulses;
 float seconds,power,start[3],direction[3],end[3],normal[3],distance;
} doom_kame_view_t;
/* Audio operations: 0=start/seek, 1=position, 2=stop. -1 means unavailable. */
extern double (*R_KamehamehaAudio)(int operation,double seconds);
#define KAME_LAUNCH_SECONDS 8.24f
#define KAME_IMPACT_SECONDS 14.09f
#define KAME_END_SECONDS 17.28f
void P_KamehamehaCancel(player_t *player);
int P_KamehamehaToggle(player_t *player);
int P_KamehamehaEnabled(const player_t *player);
int P_KamehamehaView(int player,doom_kame_view_t *view);
#ifdef __cplusplus
}
#endif
#endif
