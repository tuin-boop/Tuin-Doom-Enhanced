#ifndef P_TINY_H
#define P_TINY_H
#include "d_player.h"
#define TINY_FACTOR 128
extern int tinyJetpack;
boolean P_TinyActor(const mobj_t *mo);
boolean P_TinyActive(void);
boolean P_TinyFlying(void);
boolean P_SetTiny(player_t *player,boolean on);
void P_TinyMove(player_t *player);
void P_TinyTick(player_t *player);
void P_TinyKey(int key,int down);
void P_TinyPad(int up,int down,int boost);
void P_TinyRelease(void);
int P_TinyInput(void);
void P_TinySetInput(int bits);
#endif
