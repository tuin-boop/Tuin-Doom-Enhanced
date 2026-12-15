// Ant-size exploration uses real collision dimensions, not a low camera cheat.
#include "doomdef.h"
#include "doomstat.h"
#include "p_local.h"
#include "p_tiny.h"
#include <math.h>
int tinyJetpack=1;
static int upKey,downKey,upPad,downPad,boostPad;
extern boolean gamekeydown[];
extern int key_speed;
boolean P_TinyActor(const mobj_t *mo){return mo&&mo->player&&mo->type==MT_PLAYER&&mo->height==mobjinfo[MT_PLAYER].height/TINY_FACTOR&&mo->radius==mobjinfo[MT_PLAYER].radius/TINY_FACTOR;}
boolean P_TinyActive(void){return P_DebugAllowed()&&P_TinyActor(players[consoleplayer].mo);}
boolean P_TinyFlying(void){return P_TinyActive()&&tinyJetpack;}
int P_TinyInput(void){return upKey|(downKey<<1)|(upPad<<2)|(downPad<<3)|(boostPad<<4);}
void P_TinySetInput(int b){upKey=b&1;downKey=(b>>1)&1;upPad=(b>>2)&1;downPad=(b>>3)&1;boostPad=(b>>4)&1;}
void P_TinyRelease(void){upKey=downKey=upPad=downPad=boostPad=0;}
void P_TinyKey(int key,int down){if(key==' ')upKey=down!=0;else if(key=='c')downKey=down!=0;}
void P_TinyPad(int up,int down,int boost){upPad=up!=0;downPad=down!=0;boostPad=boost!=0;}
boolean P_SetTiny(player_t *player,boolean on){
    mobj_t *mo=player?player->mo:NULL;
    if(!mo||!P_DebugAllowed()||player->playerstate!=PST_LIVE)return false;
    if(P_TinyActor(mo)==on)return true;
    fixed_t radius=mo->radius,height=mo->height;
    mo->radius=mobjinfo[MT_PLAYER].radius/(on?TINY_FACTOR:1);
    mo->height=mobjinfo[MT_PLAYER].height/(on?TINY_FACTOR:1);
    if(!on&&(!P_CheckPosition(mo,mo->x,mo->y)||tmceilingz-(mo->z>tmfloorz?mo->z:tmfloorz)<mo->height)){
        mo->radius=radius;mo->height=height;
        player->message="NOT ENOUGH ROOM TO GROW. MOVE TO AN OPEN AREA.";return false;
    }
    mo->momx=mo->momy=mo->momz=0;
    player->viewheight=VIEWHEIGHT/(on?TINY_FACTOR:1);player->deltaviewheight=0;
    player->viewz=mo->z+player->viewheight;
    if(on&&tinyJetpack)mo->flags|=MF_NOGRAVITY;
    else if(!debugfly)mo->flags&=~MF_NOGRAVITY;
    P_TinyRelease();player->message=on?(tinyJetpack?"ANT SIZE: JETPACK READY":"ANT SIZE: WALKING"):"NORMAL SIZE RESTORED.";
    return true;
}
void P_TinyTick(player_t *player){
    if(!P_TinyActor(player->mo))return;
    if(tinyJetpack&&P_DebugAllowed()&&player->playerstate==PST_LIVE)player->mo->flags|=MF_NOGRAVITY;
    else player->mo->flags&=~MF_NOGRAVITY;
}
void P_TinyMove(player_t *player){
    mobj_t *mo=player->mo;ticcmd_t *cmd=&player->cmd;
    boolean fly=tinyJetpack&&P_DebugAllowed();
    boolean boost=gamekeydown[key_speed]||boostPad;
    fixed_t speed=fly?FRACUNIT/40:FRACUNIT*3/1000;
    if(fly&&boost)speed*=3;
    fixed_t forward=cmd->forwardmove*speed,side=cmd->sidemove*speed;
    fixed_t flat=fly?(fixed_t)(cos(tourpitch)*FRACUNIT):FRACUNIT;
    angle_t a=mo->angle>>ANGLETOFINESHIFT,s=(mo->angle-ANG90)>>ANGLETOFINESHIFT;
    mo->momx=FixedMul(FixedMul(forward,flat),finecosine[a])+FixedMul(side,finecosine[s]);
    mo->momy=FixedMul(FixedMul(forward,flat),finesine[a])+FixedMul(side,finesine[s]);
    if(fly){
        mo->momz=FixedMul(forward,(fixed_t)(sin(tourpitch)*FRACUNIT));
        mo->momz+=((upKey||upPad)?50*speed:0)-((downKey||downPad)?50*speed:0);
    }else if(mo->z<=mo->floorz&&mo->momz==0&&upKey)mo->momz=8*FRACUNIT/TINY_FACTOR;
}
