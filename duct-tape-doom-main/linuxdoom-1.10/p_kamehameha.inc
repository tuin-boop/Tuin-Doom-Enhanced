// Session-only destruction-test cheat. The normal BFG states/ammo remain intact.
#include "p_kamehameha.h"
#include "p_tick.h"
#include "p_digwall.h"
double (*R_KamehamehaAudio)(int operation,double seconds)=NULL;
typedef struct {int enabled,cooldown,wasAttack;unsigned level;doom_kame_view_t view;} kame_state_t;
static kame_state_t kameState[MAXPLAYERS];
// Quick fire plays only the last .75 seconds of the beam sound and one second
// of its impact tail. Map that short beam onto the existing visual timeline.
#define KAME_QUICK_BEAM_SECONDS .75f
#define KAME_QUICK_TAIL_SECONDS 1.f
static float kameTimeline(const doom_kame_view_t *v,double audio){
 if(v->total&&audio<KAME_IMPACT_SECONDS)return KAME_LAUNCH_SECONDS+(float)(audio-(KAME_IMPACT_SECONDS-KAME_QUICK_BEAM_SECONDS))*(KAME_IMPACT_SECONDS-KAME_LAUNCH_SECONDS)/KAME_QUICK_BEAM_SECONDS;
 return (float)audio;
}
static double kameAudioOffset(const doom_kame_view_t *v){
 if(v->total&&v->seconds<KAME_IMPACT_SECONDS)return KAME_IMPACT_SECONDS-KAME_QUICK_BEAM_SECONDS+(v->seconds-KAME_LAUNCH_SECONDS)*KAME_QUICK_BEAM_SECONDS/(KAME_IMPACT_SECONDS-KAME_LAUNCH_SECONDS);
 return v->seconds;
}
static int kameAllowed(void){return !netgame&&!demoplayback&&!demorecording&&!arcade_active&&!RunReplay_Playing();}
int P_KamehamehaEnabled(const player_t *p){return p&&p>=players&&p<players+MAXPLAYERS&&kameState[p-players].enabled&&kameAllowed();}
void P_KamehamehaCancel(player_t *p){
 if(p<players||p>=players+MAXPLAYERS)return;
 if(kameState[p-players].view.phase&&R_KamehamehaAudio)R_KamehamehaAudio(2,0);
 kameState[p-players].view.phase=0;
}
int P_KamehamehaToggle(player_t *p){
 int n=(int)(p-players);if(n<0||n>=MAXPLAYERS)return 0;
 if(!kameAllowed()||!SV_Active()){p->message="KAMEHAMEHA REQUIRES LOCAL SOLID-MAP PLAY";return 0;}
 kameState[n].enabled=!kameState[n].enabled;kameState[n].view.phase=0;if(R_KamehamehaAudio)R_KamehamehaAudio(2,0);kameState[n].cooldown=0;kameState[n].level=r_levelserial;
 if(kameState[n].enabled){
  p->weaponowned[wp_bfg]=true;p->ammo[am_cell]=p->maxammo[am_cell];p->pendingweapon=wp_bfg;
  p->message="KAMEHAMEHA ON - PRESS FIRE FOR THE FULL CHARGE AND BEAM";
 }else {p->message="KAMEHAMEHA OFF - NORMAL BFG";S_StopSound(p->mo);}
 return kameState[n].enabled;
}
int P_KamehamehaView(int player,doom_kame_view_t *view){
 if(player<0||player>=MAXPLAYERS||!view||!P_KamehamehaEnabled(&players[player])||kameState[player].level!=r_levelserial)return 0;
 *view=kameState[player].view;
 if(view->phase&&R_KamehamehaAudio){double t=R_KamehamehaAudio(1,0);if(t>=0)view->seconds=kameTimeline(view,t);}
 if(view->phase)view->phase=view->seconds<KAME_LAUNCH_SECONDS?1:view->seconds<KAME_IMPACT_SECONDS?2:3;
 return view->phase!=0;
}
static void kameTrace(player_t *p,doom_kame_view_t *v){
 double yaw=p->mo->angle*(6.283185307179586/4294967296.0),pitch=(freeaim&&p==&players[consoleplayer])?fmax(-1.5,fmin(1.5,tourpitch)):0;
 float point[6]={0};int owner=0;float fraction;
 v->start[0]=p->mo->x/(float)FRACUNIT;v->start[1]=p->mo->y/(float)FRACUNIT;v->start[2]=p->viewz/(float)FRACUNIT-6;
 v->direction[0]=(float)(cos(yaw)*cos(pitch));v->direction[1]=(float)(sin(yaw)*cos(pitch));v->direction[2]=(float)sin(pitch);
 fraction=SV_Trace(v->start[0],v->start[1],v->start[2],v->direction[0]*2048,v->direction[1]*2048,v->direction[2]*2048,point,&owner);
 v->distance=fraction*2048;
 for(int i=0;i<3;++i){v->end[i]=v->start[i]+v->direction[i]*v->distance;v->normal[i]=fraction<1?point[i+3]:0;}
}
static void kameExplode(player_t *p,doom_kame_view_t *v){
 HL_Shot(NUMWEAPONS,0);
 // Retain every ordinary door shield, surface toggle and breach/depth cap.
 if(p_player_surface_damage&&v->distance<2048){
  float mainHit[6];for(int i=0;i<3;++i){mainHit[i]=v->end[i];mainHit[i+3]=v->normal[i];}
  // One ball-shaped cut, never separate axis-projected or wall-stretched cuts.
  SV_SphericalImpact(mainHit,128);
 }
 thinker_t *next;
 for(thinker_t *th=thinkercap.next;th!=&thinkercap;th=next){
  next=th->next;if(th->function.acp1!=(actionf_p1)P_MobjThinker)continue;
  mobj_t *m=(mobj_t*)th;if(m==p->mo||!(m->flags&MF_SHOOTABLE)||m->health<=0)continue;
  float dx=m->x/(float)FRACUNIT-v->end[0],dy=m->y/(float)FRACUNIT-v->end[1],dz=(m->z+m->height/2)/(float)FRACUNIT-v->end[2];
  float distance=sqrtf(dx*dx+dy*dy+dz*dz);
  if(distance<256&&P_CheckSight(p->mo,m))P_DamageMobj(m,p->mo,p->mo,(int)(5000*(1-distance/256)));
 }
 HL_End();
}
static int kameWeaponTick(player_t *p,int blocked){
 kame_state_t *s=&kameState[p-players];doom_kame_view_t *v=&s->view;int attack=(p->cmd.buttons&BT_ATTACK)!=0;
 if(s->level!=r_levelserial){memset(v,0,sizeof(*v));s->cooldown=0;s->level=r_levelserial;if(R_KamehamehaAudio)R_KamehamehaAudio(2,0);}
 if(!P_KamehamehaEnabled(p)||p->readyweapon!=wp_bfg||p->pendingweapon!=wp_nochange||p->health<=0||blocked){
  if(v->phase&&R_KamehamehaAudio)R_KamehamehaAudio(2,0);v->phase=0;s->wasAttack=attack;return 0;
 }
 p->psprites[ps_weapon].state=&states[weaponinfo[wp_bfg].readystate];p->psprites[ps_weapon].tics=1;
 p->psprites[ps_weapon].sx=FRACUNIT;p->psprites[ps_weapon].sy=WEAPONTOP;p->psprites[ps_flash].state=NULL;
 p->attackdown=attack;p->refire=0;
 if(s->cooldown>0)--s->cooldown;
 if(!v->phase&&attack&&!s->wasAttack&&!s->cooldown){
  memset(v,0,sizeof(*v));v->total=(p->cmd.buttons&BT_ROMERO_ALT)!=0;
  v->phase=v->total?2:1;v->seconds=v->total?KAME_LAUNCH_SECONDS:0;
  kameTrace(p,v);P_NoiseAlert(p->mo,p->mo);
  if(R_KamehamehaAudio)R_KamehamehaAudio(0,kameAudioOffset(v));
 }
 s->wasAttack=attack;if(!v->phase)return 1;
 double time=R_KamehamehaAudio?R_KamehamehaAudio(1,0):-1;
 if(time<0){
  // Rewind silences old audio; resume the restored timeline at its offset.
  if(R_KamehamehaAudio)time=R_KamehamehaAudio(0,kameAudioOffset(v));
  if(time<0)time=kameAudioOffset(v)+1.0/TICRATE;
 }
 v->seconds=kameTimeline(v,time);v->charge=(int)(v->seconds*TICRATE);v->power=fminf(1,v->seconds/(float)KAME_LAUNCH_SECONDS);
 if(v->seconds>=(v->total?KAME_IMPACT_SECONDS+KAME_QUICK_TAIL_SECONDS:KAME_END_SECONDS)){v->phase=0;s->cooldown=35;if(R_KamehamehaAudio)R_KamehamehaAudio(2,0);return 1;}
 if(v->seconds>=KAME_IMPACT_SECONDS){if(v->phase!=3)kameExplode(p,v);v->phase=3;}
 else if(v->seconds<KAME_LAUNCH_SECONDS)kameTrace(p,v);
 // Lock the destination at launch. The travelling beam is visual only: no
 // actor damage (including explosive barrels), terrain cuts or moving trail.
 else {if(v->phase!=2)kameTrace(p,v);v->phase=2;}
 p->psprites[ps_weapon].sy+=(fixed_t)(sin(leveltime*.9)*v->power*FRACUNIT);return 1;
}
