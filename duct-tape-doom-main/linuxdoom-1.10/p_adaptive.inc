// Single-player pressure, measured in simulation ticks so slow motion, saves
// and clean-run playback use the same combat window.
int p_adaptiveai,p_attackarena;
void (*R_AdaptiveFX)(const mobj_t*,int);
static void AdaptiveFX(mobj_t *m,int effect)
{
    if(R_AdaptiveFX) R_AdaptiveFX(m,effect);
}

static void AdaptiveClearActors(void)
{
    if(!thinkercap.next) return;
    for(thinker_t *t=thinkercap.next;t!=&thinkercap;t=t->next)
        if(t->function.acp1==(actionf_p1)P_MobjThinker) {
            mobj_t *m=(mobj_t*)t;
            memset(&m->adaptive,0,sizeof(m->adaptive));
        }
}
static unsigned adaptiveSerial;
static struct {
    int level, ticks, kills, health, lost;
} adaptive;

static int AdaptiveAllowed(void)
{
    return p_adaptiveai && !netgame && !arcade_active && !demoplayback && !demorecording;
}

static void AdaptiveReset(void)
{
    memset(&adaptive,0,sizeof(adaptive));
    adaptiveSerial=r_levelserial;
}

void P_SetAdaptiveAI(int enabled)
{
    if(enabled!=p_adaptiveai) { AdaptiveReset(); if(!enabled) AdaptiveClearActors(); }
    p_adaptiveai=enabled;
}

int P_AdaptiveLevel(void)
{
    return AdaptiveAllowed() && adaptiveSerial==r_levelserial ? adaptive.level : 0;
}

enum { ADAPTIVE_WINDOW = 8*TICRATE };

void P_AdaptiveTick(void)
{
    player_t *p=&players[consoleplayer];
    if(adaptiveSerial!=r_levelserial) AdaptiveReset();
    if(!AdaptiveAllowed() || p->health<=0 || p->playerstate!=PST_LIVE) {
        AdaptiveReset();
        return;
    }
    if(p_attackarena){adaptive.level=2;return;}
    if(!adaptive.health) adaptive.kills=p->killcount;
    if(adaptive.health>p->health) adaptive.lost+=adaptive.health-p->health;
    adaptive.health=p->health;
    if(p->health<45 || adaptive.lost>=25) adaptive.level=0;
    if(++adaptive.ticks<ADAPTIVE_WINDOW) return;

    int kills=p->killcount-adaptive.kills;
    if(kills>=2 && p->health>=60 && adaptive.lost<20) {
        if(adaptive.level<2) ++adaptive.level;
    } else if(adaptive.level && (!kills || adaptive.lost>=20 || p->health<60)) {
        --adaptive.level;
    }
    adaptive.kills=p->killcount;
    adaptive.ticks=adaptive.lost=0;
}

int P_AdaptiveSave(unsigned char *data)
{
    if(!AdaptiveAllowed() || adaptiveSerial!=r_levelserial) return 0;
    // Only actors with pending actions need an extension. Store indices in
    // thinker order, never addresses. Keep reading the original AAI1 block.
    int bytes=0,index=0;
    for(thinker_t *t=thinkercap.next;t!=&thinkercap;t=t->next){
        if(t->function.acp1!=(actionf_p1)P_MobjThinker) continue;
        mobj_t *m=(mobj_t*)t;
        if(m->adaptive.move || m->adaptive.delay || m->adaptive.aux){
            if(data){
                memcpy(data+bytes,&index,4);
                memcpy(data+bytes+4,&m->adaptive,sizeof(m->adaptive));
            }
            bytes+=4+sizeof(m->adaptive);
        }
        ++index;
    }
    if(bytes){
        if(data){
            memcpy(data+bytes,&bytes,4);
            memcpy(data+bytes+4,"AAI3",4);
            memcpy(data+bytes+8,&adaptive,sizeof(adaptive));
        }
        return bytes+8+sizeof(adaptive);
    }
    if(data) {
        memcpy(data,"AAI1",4);
        memcpy(data+4,&adaptive,sizeof(adaptive));
    }
    return 4+sizeof(adaptive);
}

int P_AdaptiveLoad(const unsigned char *data,int length)
{
    int size=4+sizeof(adaptive);
    AdaptiveReset();
    if(length<size) return 0;
    int stride=!memcmp(data+length-size,"AAI3",4)?4+sizeof(((mobj_t*)0)->adaptive):8;
    if(stride!=8 || !memcmp(data+length-size,"AAI2",4)){
        int bytes,index=0;
        if(length<size+4) return 0;
        memcpy(&bytes,data+length-size-4,4);
        if(bytes<0 || bytes%stride || bytes>length-size-4) return 0;
        size+=4+bytes;
        const unsigned char *next=data+length-size;
        for(thinker_t *t=thinkercap.next;AdaptiveAllowed() && bytes && t!=&thinkercap;t=t->next){
            if(t->function.acp1!=(actionf_p1)P_MobjThinker) continue;
            int id;memcpy(&id,next,4);
            if(id==index){
                mobj_t *m=(mobj_t*)t;
                memcpy(&m->adaptive,next+4,stride-4);
                next+=stride;bytes-=stride;
            }
            ++index;
        }
    } else if(memcmp(data+length-size,"AAI1",4)) return 0;
    if(AdaptiveAllowed()) {
        memcpy(&adaptive,data+length-sizeof(adaptive),sizeof(adaptive));
        if((unsigned)adaptive.level>2 || (unsigned)adaptive.ticks>=15*TICRATE ||
           (unsigned)adaptive.lost>10000 || (unsigned)adaptive.health>10000 ||
           adaptive.kills<0) AdaptiveReset();
        // Keep the pressure from older saves but discard an overlong sample.
        else if(adaptive.ticks>=ADAPTIVE_WINDOW) {
            adaptive.ticks=adaptive.lost=adaptive.health=0;
        }
    }
    return size;
}

static int AdaptivePlayerTarget(mobj_t *actor)
{
    return actor->health>0 && actor->target &&
           actor->target->player && actor->target->health>0 && !P_BossOwnsAttacks(actor);
}

static int AdaptiveTarget(mobj_t *actor)
{
    return P_AdaptiveLevel() && AdaptivePlayerTarget(actor);
}

static int AdaptiveDistance(mobj_t *actor)
{
    return P_AproxDistance(actor->target->x-actor->x,actor->target->y-actor->y)/FRACUNIT;
}

static void AdaptiveThrust(mobj_t *actor,angle_t angle,int speed)
{
    unsigned fine=angle>>ANGLETOFINESHIFT;
    actor->momx=FixedMul(speed*FRACUNIT,finecosine[fine]);
    actor->momy=FixedMul(speed*FRACUNIT,finesine[fine]);
}

#include "p_adaptive_moves.inc"

static int AdaptiveCharge(mobj_t *actor)
{
    if((actor->type!=MT_SERGEANT && actor->type!=MT_SHADOWS) || !AdaptiveTarget(actor) || actor->reactiontime ||
       actor->z!=actor->floorz || actor->momx || actor->momy) return 0;
    int distance=AdaptiveDistance(actor);
    if(distance<72 || distance>136 || P_Random()>=24*adaptive.level ||
       !P_CheckSight(actor,actor->target)) return 0;
    S_StartSound(actor,sfx_sgtatk);
    P_SetMobjState(actor,S_SARG_ATK1);
    return 1;
}

// Launch during the second wind-up frame. Normal movement handles walls
// and the original strike frame still requires melee range and sight.
void A_PosAttack(mobj_t *actor);
void P_AdaptiveAttackFrame(mobj_t *actor,statenum_t state)
{
    if(!AdaptiveTarget(actor)) return;
    AdaptivePlan(actor,state);
    if(state==S_POSS_ATK3 && actor->type==MT_POSSESSED) {
        if(adaptive.level==2 && P_Random()<72 && P_CheckSight(actor,actor->target))
            { AdaptiveFX(actor,AX_CHARGE); A_PosAttack(actor); }
        return;
    }
    int imp=state==S_TROO_ATK2 && actor->type==MT_TROOP;
    if(!imp && !(state==S_SARG_ATK2 && (actor->type==MT_SERGEANT || actor->type==MT_SHADOWS))) return;
    int distance=AdaptiveDistance(actor);
    if(distance<64 || distance>136 || actor->z!=actor->floorz || actor->tics<=0 ||
       (imp && (actor->ceilingz-actor->z-actor->height<12*FRACUNIT || P_Random()>=80)) ||
       !P_CheckSight(actor,actor->target)) return;
    int speed=(distance-36)/actor->tics;
    if(imp)HL_Leap(actor);
    AdaptiveThrust(actor,actor->angle,speed>16?16:speed);
    AdaptiveFX(actor,actor->type==MT_SHADOWS?AX_VEIL:AX_DUST);
    if(imp || (actor->type==MT_SHADOWS && adaptive.level==2 && actor->ceilingz-actor->z-actor->height>=12*FRACUNIT))
        actor->momz=4*FRACUNIT;
}

static void AdaptiveVolley(mobj_t *actor,int imp)
{
    mobjtype_t type=imp?MT_TROOPSHOT:MT_HEADSHOT;
    int level=P_AdaptiveLevel();
    // Allow occasional volleys before a streak, but never during recovery.
    int baseline=!level && AdaptiveAllowed() && adaptiveSerial==r_levelserial &&
        adaptive.health>=60 && adaptive.lost<20;
    if((!level && !baseline) || !AdaptivePlayerTarget(actor) || AdaptiveDistance(actor)<128 || !P_CheckSight(actor,actor->target)) {
        P_SpawnMissile(actor,actor->target,type);
        return;
    }
    int chance=level==2 ? (imp?128:85) : (level?64:26);
    int volley=P_Random()<chance;
    angle_t spread=imp?ANG45/4:ANG45/10;
    if(!volley || imp) P_SpawnMissile(actor,actor->target,type);
    if(volley) {
        AdaptiveFX(actor,imp?AX_FIRE:AX_PLASMA);
        P_SpawnSpreadMissile(actor,actor->target,type,spread);
        P_SpawnSpreadMissile(actor,actor->target,type,-spread);
    }
    if(level && !imp && P_Random()<96)
        { AdaptiveFX(actor,AX_TRAIL); AdaptiveThrust(actor,actor->angle+(P_Random()<128?ANG90:ANG270),4); }
}
