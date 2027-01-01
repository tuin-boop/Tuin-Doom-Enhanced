// Short, interruptible plans. The attack state supplies the wind-up and
// the normal thinker still owns movement, collision, pain and death.
enum {
    AM_RUSH=1, AM_SWEEP, AM_BEND, AM_SLAM, AM_TWINS, AM_RAIN,
    AM_CARPET, AM_BURST, AM_BACKHOP, AM_FORK, AM_WALL, AM_STOMP,
    AM_FAN, AM_ARC, AM_FLAME, AM_WAVE, AM_REVIVE, AM_MORTAR, AM_DIVE
};

static angle_t AdaptiveSide(void){ return P_Random()<128 ? ANG90 : ANG270; }

static void AdaptiveStart(mobj_t *m,int move,int cooldown,int fx)
{
    m->adaptive.move=move;
    m->adaptive.age=0;
    m->adaptive.delay=cooldown;
    AdaptiveFX(m,fx);
}

static int AdaptiveReady(mobj_t *m,int chance)
{
    return !m->adaptive.delay && !m->adaptive.move &&
        P_Random()<chance && P_CheckSight(m,m->target);
}

static void AdaptiveStep(mobj_t *m,angle_t direction,int speed,int fx)
{
    AdaptiveThrust(m,direction,speed);
    AdaptiveFX(m,fx);
}

static void AdaptivePlan(mobj_t *m,statenum_t state)
{
    int hard=adaptive.level==2;
    if(state==S_VILE_HEAL1 || state==S_VILE_HEAL2 || state==S_VILE_HEAL3){
        if(hard && m->tics>1) m->tics=(m->tics+1)/2;
        return;
    }
    if(m->adaptive.delay || m->adaptive.move) return;
    if(state!=m->info->missilestate && state!=S_CPOS_ATK3 && state!=S_SKEL_MISS2 &&
       state!=S_BSPI_ATK3 && state!=S_PAIN_ATK3 && state!=S_VILE_ATK2 &&
       state!=S_SPID_ATK3) return;
    int d=AdaptiveDistance(m);
    int room=(m->ceilingz-m->z-m->height)/FRACUNIT;
    switch(state){
    case S_SPOS_ATK1:
        if(hard && d>100 && d<350 && AdaptiveReady(m,105)){
            AdaptiveStart(m,AM_RUSH,55,AX_DUST);
            AdaptiveThrust(m,m->angle,9);
        }
        break;
    case S_CPOS_ATK1:
    case S_CPOS_ATK3:
        if(hard && AdaptiveReady(m,95)){
            AdaptiveStart(m,AM_SWEEP,65,AX_DUST);
            AdaptiveThrust(m,m->angle+AdaptiveSide(),5);
        }
        break;
    case S_SKULL_ATK1:
        if(m->tics>6) m->tics=7;
        if(hard && d>140 && AdaptiveReady(m,110))
            AdaptiveStart(m,AM_BEND,48,AX_FIRE);
        else AdaptiveFX(m,AX_TRAIL);
        break;
    case S_BOS2_ATK1:
        if(hard && d>=80 && d<=206 && AdaptiveReady(m,115)){
            AdaptiveStart(m,AM_RUSH,70,AX_DUST);
            AdaptiveThrust(m,m->angle,15);
            S_StartSound(m,sfx_sgtatk);
        }
        break;
    case S_BOSS_ATK1:
        if(hard && d<320 && room>=22 && !P_BossSecondPhase(m) &&
           m->z==m->floorz && AdaptiveReady(m,100)){
            AdaptiveStart(m,AM_SLAM,120,AX_HEAL);
            m->momz=6*FRACUNIT;
            S_StartSound(m,sfx_bgsit1);
        }
        break;
    case S_SKEL_MISS2:
        if(d>136 && AdaptiveReady(m,150)){
            AdaptiveStep(m,m->angle+AdaptiveSide(),4,AX_SMOKE);
            if(hard) AdaptiveStart(m,room>=88 && d<600 && P_Random()<128 ?
                AM_RAIN:AM_TWINS,86,AX_CHARGE);
            else m->adaptive.delay=35;
        }
        break;
    case S_FATT_ATK1:
        if(hard && d>=160 && AdaptiveReady(m,145))
            AdaptiveStart(m,room>=72 && d<640 && P_Random()<128 ?
                AM_CARPET:AM_SWEEP,110,AX_FIRE);
        break;
    case S_BSPI_ATK1:
    case S_BSPI_ATK3:
        if(AdaptiveReady(m,110)){
            if(hard && d<220 && room>=22 && m->z==m->floorz){
                AdaptiveStart(m,AM_BACKHOP,80,AX_SHOCK);
            }else{
                AdaptiveStep(m,m->angle+AdaptiveSide(),4,AX_PLASMA);
                if(hard) AdaptiveStart(m,AM_BURST,75,AX_SHOCK);
                else m->adaptive.delay=35;
            }
        }
        break;
    case S_PAIN_ATK3:
        if(hard && d>170 && AdaptiveReady(m,108))
            AdaptiveStart(m,AM_FORK,100,AX_FIRE);
        break;
    case S_VILE_ATK2:
        if(hard && d>128 && AdaptiveReady(m,99))
            AdaptiveStart(m,AM_WALL,145,AX_FIRE);
        break;
    case S_CYBER_ATK1:
        if(hard && !P_BossPhaseBusy(m) && AdaptiveReady(m,138)){
            mobj_t *p=m->target;
            if(d>=256 && d<=520 && m->ceilingz-m->z>=192*FRACUNIT &&
               p->ceilingz-p->floorz>=192*FRACUNIT && abs(m->z-p->floorz)<32*FRACUNIT &&
               P_Random()<100){
                AdaptiveStart(m,AM_MORTAR,154,AX_CHARGE);
                m->adaptive.markx=p->x;m->adaptive.marky=p->y;
                m->adaptive.aux=0;
            }else AdaptiveStart(m,d<192?AM_STOMP:AM_FAN,115,d<192?AX_DUST:AX_CHARGE);
        }
        break;
    case S_SPID_ATK1:
    case S_SPID_ATK3:
        if(hard && d>200 && !P_BossSecondPhase(m) && AdaptiveReady(m,100)){
            AdaptiveStart(m,AM_SWEEP,90,AX_SHOCK);
            AdaptiveThrust(m,m->angle,5);
        }
        break;
    default:break;
    }
}

static void AdaptiveLead(mobj_t *m,mobjtype_t type)
{
    mobj_t aim=*m->target;
    int lead=AdaptiveDistance(m)/20;
    if(lead>10) lead=10;
    aim.x+=aim.momx*lead/2;
    aim.y+=aim.momy*lead/2;
    AdaptiveFX(m,type==MT_ROCKET?AX_SMOKE:AX_HEAL);
    P_SpawnMissile(m,&aim,type);
}

// Ballistic shots share the engine's wall/ceiling impacts. Vertical velocity
// is changed once per simulation tick, independent of render frame rate.
static void AdaptiveArc(mobj_t *m,mobjtype_t type,angle_t offset,int travel)
{
    mobj_t *s=P_SpawnSpreadMissile(m,m->target,type,offset);
    if(!(s->flags&MF_MISSILE)) return;
    int d=AdaptiveDistance(m);
    int speed=d/travel;
    if(speed<2) speed=2;
    if(speed>25) speed=25;
    AdaptiveThrust(s,s->angle,speed);
    s->momz=(m->target->z+24*FRACUNIT-s->z)/travel+(travel+1)*FRACUNIT/2;
    s->adaptive.move=AM_ARC;
    s->tracer=NULL;
}

static void AdaptiveGround(mobj_t *m,int stomp)
{
    mobj_t *p=m->target;
    AdaptiveFX(m,stomp?AX_STOMP:AX_SLAM);
    S_StartSound(m,sfx_barexp);
    if(AdaptiveDistance(m)<192 && abs(p->z-m->z)<64*FRACUNIT && P_CheckSight(m,p)){
        AdaptiveThrust(p,R_PointToAngle2(m->x,m->y,p->x,p->y),stomp?14:7);
        p->momz=stomp?7*FRACUNIT:4*FRACUNIT;
    }
    if(!stomp){
        for(int i=0;i<8;i++){
            mobj_t *s=P_SpawnPortMissile(m,p,MT_BRUISERSHOT,i*ANG45,2);
            if(!(s->flags&MF_MISSILE)) continue;
            s->momz=-3*FRACUNIT;
            s->adaptive.move=AM_WAVE;
        }
    }
}

// A wall of independent flame actors. Each expires via its original state
// sequence. Check sight both across the casting path and across the flame.
static void AdaptiveFirewall(mobj_t *m)
{
    mobj_t *p=m->target;
    unsigned right=(m->angle+ANG90)>>ANGLETOFINESHIFT;
    unsigned forward=m->angle>>ANGLETOFINESHIFT;
    for(int i=-3;i<=3;i++){
        fixed_t x=p->x+FixedMul(48*FRACUNIT,finecosine[forward])+FixedMul(i*28*FRACUNIT,finecosine[right]);
        fixed_t y=p->y+FixedMul(48*FRACUNIT,finesine[forward])+FixedMul(i*28*FRACUNIT,finesine[right]);
        mobj_t *flame=P_SpawnMobj(x,y,ONFLOORZ,MT_FIRE);
        if(abs(flame->z-p->z)>24*FRACUNIT || !P_CheckSight(m,flame) || !P_CheckSight(p,flame)){
            P_RemoveMobj(flame);
            continue;
        }
        flame->target=m;
        flame->adaptive.move=AM_FLAME;
        AdaptiveFX(flame,AX_FIRE);
    }
    S_StartSound(m,sfx_flamst);
}

// Ground targets are frozen at wind-up. The rocket inherits its marker so
// the warning survives the shooter dying or switching targets.
enum { FLIGHT=38 };
int P_StrikeMark(const mobj_t *m,int index,fixed_t *x,fixed_t *y)
{
    if(m->type==MT_ROCKET && m->adaptive.move==AM_DIVE && (m->flags&MF_MISSILE) && index==0){
        *x=m->adaptive.markx;*y=m->adaptive.marky;
        return FLIGHT-m->adaptive.age;
    }
    if(m->type!=MT_CYBORG || P_BossOwnsAttacks(m) || m->adaptive.move!=AM_MORTAR || m->health<=0 ||
       index<m->adaptive.aux || index>2) return 0;
    *x=m->adaptive.markx+(index==0?0:60*FRACUNIT);
    *y=m->adaptive.marky+(index==0?0:(index==1?82:-82)*FRACUNIT);
    return FLIGHT+6+24*index-m->adaptive.age;
}

// Smoothstep horizontal motion, ballistic vertical motion. Resolve the last
// step against the real floor. P_XYMovement still handles intercepted shots.
static void AdaptiveDive(mobj_t *r,int t)
{
    int left=FLIGHT-t;
    if(left<1) return;
    int total=left*left*(3*FLIGHT-2*left);
    int step=total-(left-1)*(left-1)*(3*FLIGHT-2*(left-1));
    fixed_t x=r->adaptive.markx,y=r->adaptive.marky;
    r->momx=(fixed_t)(((long long)x-r->x)*step/total);
    r->momy=(fixed_t)(((long long)y-r->y)*step/total);
    fixed_t floor=R_PointInSubsector(x,y)->sector->floorheight;
    r->momz=(floor-r->z)/left+(left-1)*(3*FRACUNIT/8);
    if(r->momx || r->momy) r->angle=R_PointToAngle2(r->x,r->y,x,y);
}

int P_MortarLaunch(mobj_t *source,mobj_t *r)
{
    if(source->adaptive.move!=AM_MORTAR || r->type!=MT_ROCKET) return 0;
    if(!P_StrikeMark(source,source->adaptive.aux,&r->adaptive.markx,&r->adaptive.marky)) return 0;
    ++source->adaptive.aux;
    HL_Mortar(r);
    r->adaptive.move=AM_DIVE;
    AdaptiveDive(r,0);
    return 1;
}

int P_AdaptiveCloaked(const mobj_t *m)
{
    return m->type==MT_SHADOWS && m->health>0 && m->adaptive.aux>=14 && P_AdaptiveLevel()==2;
}

void P_AdaptiveThink(mobj_t *m)
{
    if(!AdaptiveAllowed()) return;
    if(m->adaptive.delay) --m->adaptive.delay;
    if(m->type==MT_SHADOWS){
        if(m->momx || m->momy || m->health<=0 || !AdaptiveTarget(m) || m->tics<5 ||
           m->state==&states[S_SARG_ATK1] || m->state==&states[S_SARG_ATK2])
            m->adaptive.aux=0;
        else if(m->adaptive.aux<14) ++m->adaptive.aux;
    }
    int move=m->adaptive.move;
    if(!move) return;
    int age=++m->adaptive.age;
    if(move==AM_DIVE){
        if(!(m->flags&MF_MISSILE) || age>FLIGHT){m->adaptive.move=0;return;}
        AdaptiveDive(m,age-1);
        if(age%2==0)AdaptiveFX(m,AX_SMOKE);
        return;
    }
    if((move==AM_ARC || move==AM_WAVE) && (m->flags&MF_MISSILE)){
        if(move==AM_ARC) m->momz-=FRACUNIT;
        else if(m->z<=m->floorz+12*FRACUNIT) m->momz=0;
        if(age%3==0) AdaptiveFX(m,AX_TRAIL);
        return;
    }
    if(move==AM_FLAME && m->type==MT_FIRE){
        mobj_t *p=players[consoleplayer].mo;
        if(age%12==0 && p && p->health>0 && abs(p->z-m->z)<48*FRACUNIT &&
           P_AproxDistance(p->x-m->x,p->y-m->y)<24*FRACUNIT && P_CheckSight(m,p))
            P_DamageMobj(p,m,m->target,4);
        return;
    }
    if(move==AM_REVIVE && m->health>0 && age<14){
        if(m->tics>1) --m->tics;
        return;
    }
    if(!AdaptiveTarget(m) || age>80 || m->state==&states[m->info->painstate] ||
       m->state==&states[m->info->seestate]){
        m->adaptive.move=0;
        return;
    }
    if(move==AM_BEND && m->type==MT_SKULL && (m->flags&MF_SKULLFLY) && age>=11){
        if(P_CheckSight(m,m->target)){
            A_FaceTarget(m);
            AdaptiveThrust(m,m->angle,20);
            AdaptiveFX(m,AX_FIRE);
        }
        m->adaptive.move=0;
    }
    if(move==AM_BACKHOP && m->type==MT_BABY && m->z==m->floorz && m->tics<=6 &&
       (m->state==&states[S_BSPI_ATK1] || m->state==&states[S_BSPI_ATK3])){
        AdaptiveStep(m,m->angle+ANG180,6,AX_DUST);
        m->momz=6*FRACUNIT;
        m->adaptive.move=0;
    }
    if(move==AM_BURST && m->type==MT_BABY && m->state==&states[S_BSPI_ATK2] && m->tics<=4 &&
       m->tics>0 && P_CheckSight(m,m->target)){
        P_SpawnSpreadMissile(m,m->target,MT_ARACHPLAZ,(m->tics%2?1:-1)*(ANG45/15));
        AdaptiveFX(m,AX_PLASMA);
        if(m->tics==1) m->adaptive.move=0;
    }
    if(move==AM_RUSH && m->type==MT_KNIGHT && age==12)
        AdaptiveFX(m,AX_HEAL);
    if(move==AM_SWEEP && age>=32 && m->type!=MT_FATSO) m->adaptive.move=0;
    if(move==AM_RUSH && age%3==0 && age<=12) AdaptiveFX(m,AX_DUST);
}

// Scan only a bounded part of the local sector. No global thinker walk in
// combat, and no new path finding or player tracking through solid walls.
static int AdaptiveGroup(mobj_t *m)
{
    if(m->type!=MT_TROOP && m->type!=MT_SHADOWS && m->type!=MT_SERGEANT &&
       m->type!=MT_VILE && m->type!=MT_SHOTGUY) return 0;
    if(!AdaptiveTarget(m) || !m->subsector || m->reactiontime || m->adaptive.delay ||
       m->momx || m->momy || !(m->flags&MF_COUNTKILL) || P_Random()>=50) return 0;
    sector_t *sec=m->subsector->sector;
    int d=AdaptiveDistance(m);
    angle_t toward=R_PointToAngle2(m->x,m->y,m->target->x,m->target->y);
    if(m->type==MT_SHADOWS && d>120 && d<450 && P_CheckSight(m,m->target)){
        if(adaptive.level==2 && P_Random()<90){
            m->adaptive.delay=22;
            m->tics=30;
            AdaptiveFX(m,AX_VEIL);
            return 1;
        }
        AdaptiveStep(m,toward+(P_Random()<128?ANG45:-ANG45),5,AX_VEIL);
        m->adaptive.delay=32;
        return 1;
    }
    if(m->type==MT_SHOTGUY && d>112 && !P_CheckSight(m,m->target)){
        for(int i=0;i<sec->linecount && i<32;i++){
            line_t *l=sec->lines[i];
            int door=l->special==1 || (l->special>=26 && l->special<=28) ||
                     (l->special>=31 && l->special<=34) || l->special==117 || l->special==118;
            if(l->backsector && door && P_AproxDistance(l->dx,l->dy)<=160*FRACUNIT &&
               P_AproxDistance(m->x-l->v1->x-l->dx/2,m->y-l->v1->y-l->dy/2)<88*FRACUNIT){
                m->tics=16;m->adaptive.delay=60;return 1;
            }
        }
    }
    int budget=40;
    for(mobj_t *o=sec->thinglist;o && budget--;o=o->snext){
        if(o==m) continue;
        int range=P_AproxDistance(o->x-m->x,o->y-m->y)/FRACUNIT;
        if(m->type==MT_VILE && range<240 && range>40 && (o->flags&MF_CORPSE) &&
           o->tics==-1 && o->info->raisestate && P_CheckSight(m,o)){
            m->movedir=((R_PointToAngle2(m->x,m->y,o->x,o->y)+ANG45/2)>>29)&7;
            m->movecount=5;
            AdaptiveStep(m,m->movedir*ANG45,4,AX_HEAL);
            m->adaptive.delay=24;
            return 1;
        }
        if(range>210 || o->health<=0 || !(o->flags&MF_COUNTKILL) || o->target!=m->target) continue;
        if(m->type==MT_TROOP && o->type==MT_TROOP && range<74){
            AdaptiveStep(m,R_PointToAngle2(o->x,o->y,m->x,m->y),4,AX_DUST);
            m->adaptive.delay=32;return 1;
        }
        if(m->type==MT_SERGEANT && d>138 && (o->type==MT_TROOP || o->type==MT_CHAINGUY ||
           o->type==MT_SHOTGUY) && P_CheckSight(m,m->target)){
            AdaptiveStep(m,toward,7,AX_DUST);m->adaptive.delay=32;return 1;
        }
    }
    return 0;
}

static int AdaptiveLane(mobj_t *m)
{
    if(!AdaptiveTarget(m) || !m->subsector) return 0;
    if(m->type==MT_SKULL){
        int budget=32;
        for(mobj_t *o=m->subsector->sector->thinglist;o && budget--;o=o->snext)
            if(o!=m && o->type==MT_SKULL && o->target==m->target &&
               o->state==&states[S_SKULL_ATK1] && P_AproxDistance(o->x-m->x,o->y-m->y)<192*FRACUNIT)
                return -1;
        return 0;
    }
    if(!m->info->missilestate || m->type==MT_VILE || m->adaptive.delay) return 0;
    int budget=32,d=AdaptiveDistance(m);
    angle_t angle=R_PointToAngle2(m->x,m->y,m->target->x,m->target->y);
    int cover=0;
    for(mobj_t *o=m->subsector->sector->thinglist;o && budget--;o=o->snext){
        if(m==o || o->health<=0 || !(o->flags&MF_COUNTKILL) || o->target!=m->target)continue;
        int range=P_AproxDistance(o->x-m->x,o->y-m->y)/FRACUNIT;
        if(range>=d || range>240) continue;
        angle_t delta=R_PointToAngle2(m->x,m->y,o->x,o->y)-angle;
        if(delta+ANG45/3<ANG45*2/3 && abs(o->z-m->z)<48*FRACUNIT){
            AdaptiveStep(m,angle+AdaptiveSide(),5,AX_DUST);
            m->adaptive.delay=16;return -1;
        }
        if(o->type==MT_SERGEANT && !m->reactiontime)cover=1;
    }
    return cover && P_CheckSight(m,m->target);
}

static angle_t AdaptiveGunAimCenter(mobj_t *m)
{
    if(!AdaptiveTarget(m)) return m->angle;
    if(m->type==MT_SPIDER && m->adaptive.move==AM_SWEEP)
        return m->angle+(m->adaptive.age%24-12)*(ANG45/56);
    if(adaptive.level<2 || !m->subsector || AdaptiveDistance(m)<192) return m->angle;
    int budget=32;
    for(mobj_t *o=m->subsector->sector->thinglist;o && budget--;o=o->snext){
        if(o->type==MT_BARREL && o->health>0 &&
           P_AproxDistance(o->x-m->target->x,o->y-m->target->y)<88*FRACUNIT &&
           P_CheckSight(m,o) && P_CheckSight(m->target,o)){
            AdaptiveFX(o,AX_CHARGE);
            return R_PointToAngle2(m->x,m->y,o->x,o->y);
        }
    }
    return m->angle;
}

static angle_t AdaptiveGunAim(mobj_t *m){
    angle_t aim=AdaptiveGunAimCenter(m);
    fixed_t x=m->x,y=m->y,z=m->z;
    if(!m->target || !P_PeekShotOrigin(m,&x,&y,&z))return aim;
    // Keep the intended deviation (including a sweeping burst).
    return aim+R_PointToAngle2(x,y,m->target->x,m->target->y)
              -R_PointToAngle2(m->x,m->y,m->target->x,m->target->y);
}
