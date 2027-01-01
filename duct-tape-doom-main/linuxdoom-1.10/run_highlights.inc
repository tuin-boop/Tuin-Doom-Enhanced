// Presentation only. All references are local to the current level and rewind
// with its thinkers. Cards retain type numbers only, never retired actors.
#include <stdarg.h>
#include "run_highlights.h"
int (*HL_Enabled)(void);
int (*HL_Model)(int,int,float,int,int,int);
hl_card_t hl_cards[3];
int hl_count;
typedef struct {int count,type[3],weapon;} hl_group_t;
typedef struct {int weapon,last,hit,chain;hl_group_t victims;} hl_shot_t;
typedef struct {mobj_t *actor;int damage,hits,kills,jumping,shot,mortar,lastHit;} hl_actor_t;
typedef struct {
    int active,loaded,clock,low,lowTime,lowRecord,recovered,damage,self,close,near,barrel;
    int enemy,hurt,hitter,hits,helper,helpKills,infights,guardian;
    int revenge,clutch,pistolBoss,range,farTarget;
    int melee,kills,byType[NUMMOBJTYPES],weapons[NUMWEAPONS],ammo,clean,cleanMax;
    int punch,last,miss,missMax,locks,splats,bullet,lamp,pressure,jump;
    int rain,rainHit,rainUntil,dodged,overkill,waste,kame,serial,current;
    int times[256],alerts[256],awakened,rush,crowd;
    hl_group_t blast,chain,bfg,pair;
    hl_shot_t shots[128];
    hl_actor_t actors[256];
} hl_stats_t;
static hl_stats_t hl;
static int hl_rewinds,hl_rescued,hl_back,hl_dead;
static const char *hl_name(int t){
    switch(t){
    case MT_POSSESSED:return "ZOMBIEMAN";case MT_SHOTGUY:return "SHOTGUN GUY";
    case MT_CHAINGUY:return "CHAINGUNNER";case MT_TROOP:return "IMP";
    case MT_UNDEAD:return "REVENANT";case MT_FATSO:return "MANCUBUS";
    case MT_VILE:return "ARCH-VILE";case MT_SERGEANT:return "DEMON";
    case MT_SHADOWS:return "SPECTRE";case MT_HEAD:return "CACODEMON";
    case MT_BRUISER:return "BARON OF HELL";case MT_KNIGHT:return "HELL KNIGHT";
    case MT_SKULL:return "LOST SOUL";case MT_SPIDER:return "SPIDER MASTERMIND";
    case MT_BABY:return "ARACHNOTRON";case MT_CYBORG:return "CYBERDEMON";
    case MT_PAIN:return "PAIN ELEMENTAL";case MT_WOLFSS:return "SS GUARD";
    case MT_BARREL:return "BARREL";default:return "MONSTER";}
}
static int hl_monster(mobj_t *m){
    return m && ((m->flags&MF_COUNTKILL)||m->type==MT_SKULL) && P_ArenaTeam(m)!=ARENA_ALLY;
}
int HL_Loaded(void){return hl.loaded;}
void HL_Reset(int loaded){
    memset(&hl,0,sizeof hl);
    hl.active=!netgame&&!demoplayback&&!demorecording&&!RunReplay_Playing()&&!arcade_active;
    hl.loaded=loaded;hl.low=INT_MAX;
    hl_count=hl_rewinds=hl_rescued=hl_back=hl_dead=0;
}
static hl_actor_t *hl_find(mobj_t *m,int create){
    unsigned k=((uintptr_t)m>>5)%256;
    hl_actor_t *empty=NULL;
    for(int i=0;i<8;i++){
        hl_actor_t *a=&hl.actors[(k+i)%256];
        if(a->actor==m)return a;
        if(!a->actor&&!empty)empty=a;
    }
    if(!create)return NULL;
    if(!empty)empty=&hl.actors[k];
    memset(empty,0,sizeof *empty);empty->actor=m;return empty;
}
static hl_shot_t *hl_get(int n){
    return n>0&&n>hl.serial-128?&hl.shots[n%128]:NULL;
}
void HL_Melee(void){if(hl.active)hl.melee=1;}
void HL_Shot(int w,int last){
    if(!hl.active)return;
    hl.current=++hl.serial;
    hl_shot_t *s=hl_get(hl.current);
    memset(s,0,sizeof *s);s->weapon=w;s->last=last;s->victims.weapon=w;
    hl.ammo+=w==wp_supershotgun?2:w==wp_bfg?deh_bfg_cells_per_shot:w==NUMWEAPONS?0:1;
}
void HL_End(void){
    if(!hl.active)return;
    hl_shot_t *s=hl_get(hl.current);
    if(s&&(s->weapon==wp_pistol||s->weapon==wp_chaingun)){
        hl.miss=s->hit?0:hl.miss+1;
        if(hl.miss>hl.missMax)hl.missMax=hl.miss;
    }
    if(s&&s->weapon==NUMWEAPONS&&s->victims.count==1&&s->victims.type[0]==MT_SKULL)hl.kame=1;
    hl.current=0;
}
void HL_Spray(void *m){
    hl_actor_t *a=m&&hl.active?hl_find(m,0):NULL;hl.current=a?a->shot:0;
}
void HL_Link(void *m){if(hl.active&&hl.current)hl_find(m,1)->shot=hl.current;}
void HL_Remove(void *m){
    if(!hl.active)return;
    hl_actor_t *a=hl_find(m,0);if(!a)return;
    hl_shot_t *s=hl_get(a->shot);
    if(s&&((mobj_t*)m)->type==MT_BFG){
        if(!s->hit)hl.waste++;
        if(s->victims.count==1&&s->victims.type[0]==MT_POSSESSED)hl.overkill=1;
    }
    memset(a,0,sizeof *a);
}
void HL_Mortar(void *m){
    if(!hl.active)return;
    if(hl.clock>=hl.rainUntil){hl.rain=0;hl.rainHit=0;}
    hl_find(m,1)->mortar=1;hl.rain++;hl.rainUntil=hl.clock+4*TICRATE;
}
void HL_Leap(void *m){if(hl.active)hl_find(m,1)->jumping=hl.clock+24;}
void HL_Lock(void){if(hl.active)hl.locks++;}
void HL_Splat(void){if(hl.active)hl.splats++;}
static int hl_window(int *times,int n,int seconds){
    times[n%256]=hl.clock;
    int count=1;
    while(count<256&&count<=n&&hl.clock-times[(n-count)%256]<seconds*TICRATE)count++;
    return count;
}
void HL_Alert(void *actor){
    mobj_t *m=actor;
    if(!hl.active||!hl_monster(m)||m->target!=players[consoleplayer].mo)return;
    int count=hl_window(hl.alerts,hl.awakened++,5);
    if(count>hl.crowd)hl.crowd=count;
}
void HL_Rewind(int dead){
    if(!hl_back)hl_rewinds++;
    hl_back=1;hl_dead|=dead;
}
void HL_Tick(void){
    if(!hl.active)return;
    int hp=players[consoleplayer].health;
    if(hl_back&&hl_dead&&hp>0)hl_rescued++;
    hl_back=hl_dead=0;hl.clock++;
    hl.lowTime=hp>0&&hp<10?hl.lowTime+1:0;
    if(hl.lowTime>hl.lowRecord)hl.lowRecord=hl.lowTime;
    if(hp==1&&hl.low>1){hl.low=1;hl.near=0;}
    if(hl.low==1&&hp>=200)hl.recovered=1;
    if(P_AdaptiveLevel()==2&&hp>0)hl.pressure++;
    if(hl.rain>=3&&hl.clock>=hl.rainUntil&&!hl.rainHit&&hp>0){hl.dodged=1;hl.rain=0;}
}
static void hl_best(hl_group_t *best,hl_group_t *g){if(g->count>best->count)*best=*g;}
void HL_Damage(void *victim,void *cause,void *owner,int damage){
    if(!hl.active||damage<=0)return;
    mobj_t *m=victim,*inf=cause,*src=owner,*me=players[consoleplayer].mo;
    if(!me||m->health<=0)return;
    hl_actor_t *projectile=inf&&inf!=src?hl_find(inf,0):NULL;
    int id=inf&&inf!=src?(projectile?projectile->shot:0):src==me?hl.current:0;
    hl_shot_t *s=hl_get(id);
    int lethal=damage>=m->health;
    if(m==me){
        hl.damage+=damage;hl.clean=0;
        if(projectile&&projectile->mortar)hl.rainHit=1;
        if(src==me)hl.self+=damage;
        if(inf&&inf->type==MT_BARREL)hl.barrel++;
        if(hl_monster(src)){
            hl_actor_t *a=hl_find(src,1);
            a->damage+=damage;a->hits++;a->lastHit=hl.clock;
            if(a->damage>hl.hurt){hl.hurt=a->damage;hl.enemy=src->type;}
            if(a->hits>hl.hits){hl.hits=a->hits;hl.hitter=src->type;}
            if(!lethal&&src->type==MT_CYBORG&&inf&&inf->type==MT_ROCKET&&
               P_AproxDistance(src->x-me->x,src->y-me->y)<160*FRACUNIT)hl.close=1;
        }
        if(!lethal&&me->player->health<hl.low){
            hl.low=me->player->health;hl.near=hl_monster(src)?src->type:0;
        }
        return;
    }
    if(m->type==MT_BARREL&&lethal&&s){
        s->chain=1;hl_find(m,1)->shot=id;
    }
    if(!hl_monster(m))return;
    if(s)s->hit=1;
    if(!lethal)return;
    if(src!=me&&!s){
        if(src!=m&&hl_monster(src)){
            hl_actor_t *a=hl_find(src,1);a->kills++;hl.infights++;
            if(a->kills>hl.helpKills){hl.helpKills=a->kills;hl.helper=src->type;}
            if(m->target==me&&m->info&&m->info->missilestate&&m->state==&states[m->info->missilestate])hl.guardian=src->type;
        }
        return;
    }
    int w=s?s->weapon:me->player->readyweapon;
    int count=hl_window(hl.times,hl.kills++,10);
    if(count>hl.rush)hl.rush=count;
    hl.byType[m->type]++;
    if(w>=0&&w<NUMWEAPONS)hl.weapons[w]++;
    if(++hl.clean>hl.cleanMax)hl.cleanMax=hl.clean;
    if(w==wp_fist&&m->type==MT_BRUISER)hl.punch=1;
    if(P_BulletTimeActive())hl.bullet++;
    if(R_RunReplayLight&&R_RunReplayLight()==2)hl.lamp++;
    hl_actor_t *a=hl_find(m,0);
    if(a && a->hits && hl.clock-a->lastHit<=3*TICRATE)hl.revenge=m->type;
    if(me->player->health==1)hl.clutch=m->type;
    if(s && !s->chain && (w==wp_pistol || w==wp_chaingun || w==wp_shotgun || w==wp_supershotgun)){
        if(w==wp_pistol && (m->type==MT_CYBORG || m->type==MT_SPIDER))hl.pistolBoss=m->type;
        double dx=((double)m->x-me->x)/FRACUNIT,dy=((double)m->y-me->y)/FRACUNIT;
        int distance=(int)sqrt(dx*dx+dy*dy);
        if(distance>hl.range){hl.range=distance;hl.farTarget=m->type;}
    }
    if(m->type==MT_TROOP&&a&&a->jumping>hl.clock&&m->z>m->floorz)hl.jump=1;
    if(!s)return;
    hl_group_t *g=&s->victims;
    if(g->count<3)g->type[g->count]=m->type;
    g->count++;
    if(s->last)hl.last=m->type;
    if(s->chain)hl_best(&hl.chain,g);
    else if(w==wp_bfg)hl_best(&hl.bfg,g);
    else if(w==wp_missile&&g->count==2&&g->type[0]==MT_HEAD&&m->type==MT_HEAD)hl.pair=*g;
    else hl_best(&hl.blast,g);
}
static char hl_previous[3][36];
static void hl_add(int rank,int tone,int type,const hl_group_t *group,const char *title,const char *fmt,...){
    for(int i=0;i<3;i++)if(!strcmp(hl_previous[i],title))rank-=18;
    int pos=0;while(pos<hl_count&&hl_cards[pos].rank>=rank)pos++;
    if(pos==3)return;
    for(int j=2;j>pos;j--)hl_cards[j]=hl_cards[j-1];
    if(hl_count<3)hl_count++;
    hl_card_t *c=&hl_cards[pos];memset(c,0,sizeof *c);
    c->rank=rank;c->tone=tone;c->count=1;c->types[0]=type;
    if(group){c->death=1;c->count=group->count>3?3:group->count;memcpy(c->types,group->type,sizeof c->types);}
    snprintf(c->title,sizeof c->title,"%s",title);
    va_list args;va_start(args,fmt);vsnprintf(c->line,sizeof c->line,fmt,args);va_end(args);
}
// Separate personal times by map content and difficulty. A failed write is harmless.
static int hl_record(int ticks){
    if(hl.loaded||ticks<=0||hl_rewinds||players[consoleplayer].cheats)return 0;
    char map[32];
    if(gamemode==commercial)snprintf(map,sizeof map,"MAP%02d",gamemap);
    else snprintf(map,sizeof map,"E%dM%d",gameepisode,gamemap);
    int index=W_CheckNumForName(map);
    if(index<0||index+10>=numlumps)return 0;
    unsigned key=2166136261u^gameskill;
    for(int i=index;i<=index+10;i++){
        int n=W_LumpLength(i);if(!n)continue;
        const byte *data=W_CacheLumpNum(i,PU_CACHE);
        for(int j=0;j<n;j++)key=(key^data[j])*16777619u;
    }
    const char *path="tuin-map-times.txt";
    FILE *f=fopen(path,"r");int best=0,t;unsigned k;
    if(f){while(fscanf(f,"%x %d",&k,&t)==2)if(k==key&&t>0&&(!best||t<best))best=t;fclose(f);}
    if(best&&best<=ticks)return 0;
    f=fopen(path,"a");if(f){fprintf(f,"%08x %d\n",key,ticks);fclose(f);}
    return best?best-ticks:0;
}
static void hl_choose(int ticks,int par,int cleared,int secrets,int faster){
    static const char *guns[]={"FISTS","PISTOL","SHOTGUN","CHAINGUN","ROCKET LAUNCHER","PLASMA RIFLE","BFG","CHAINSAW","SUPER SHOTGUN"};
    static const int models[]={MT_PLAYER,MT_PLAYER,MT_SHOTGUN,MT_CHAINGUN,MT_MISC27,MT_MISC28,MT_MISC25,MT_MISC26,MT_SUPERSHOTGUN};
    hl_count=0;
    int w=0,t=0;
    for(int i=1;i<NUMWEAPONS;i++)if(hl.weapons[i]>hl.weapons[w])w=i;
    for(int i=1;i<NUMMOBJTYPES;i++)if(hl.byType[i]>hl.byType[t])t=i;
#define CARD(r,c,m,...) hl_add(r,c,m,NULL,__VA_ARGS__)
#define GROUP(r,g,...) hl_add(r,0,0,&hl.g,__VA_ARGS__)
    // Check the live world once at exit. Kill totals miss resurrections,
    // spawned enemies and Lost Souls, and cannot identify the survivor.
    int alive=0,survivor=0;
    for(thinker_t *it=thinkercap.next;it!=&thinkercap;it=it->next){
        if(it->function.acp1!=(actionf_p1)P_MobjThinker)continue;
        mobj_t *m=(mobj_t *)it;
        if(m->health<=0 || (m->flags&MF_CORPSE) || !hl_monster(m))continue;
        alive++;
        survivor=m->type;
    }
    if(alive==1)
        CARD(130,2,survivor,"THE ONE THAT GOT AWAY","ONLY THE %s SURVIVED",hl_name(survivor));
    else if(alive>1 && totalkills>0 && alive>totalkills/2 && !cleared)
        CARD(46,0,MT_PLAYER,"IN A HURRY","%d MONSTERS STILL ALIVE",alive);
    if(!hl.loaded){
        if(par>0 && ticks>3LL*par)
            CARD(44,0,MT_PLAYER,"SIGHTSEEING","OVER THREE TIMES THE PAR TIME");
        if(totalkills>0 || alive || hl.kills){
            if(!hl.serial && !hl.melee && !hl.kills){
                if(!hl.damage)
                    CARD(90,2,MT_PLAYER,"YOU CALL THAT HELL?","NO DAMAGE AND NO SHOTS FIRED");
                else
                    CARD(70,0,MT_PLAYER,"PACIFIST","NEVER USED A WEAPON");
            }else if(!hl.kills)
                CARD(49,0,MT_PLAYER,"JUST PASSING THROUGH","REACHED THE EXIT WITHOUT A KILL");
        }
    }
    if(hl.near&&hl.low<=10)CARD(99,1,hl.near,"THAT WAS CLOSE","%s LEFT YOU WITH %d HP",hl_name(hl.near),hl.low);
    else if(hl.hits>=4)CARD(72,1,hl.hitter,"PERSONAL VENDETTA","ONE %s HIT YOU %d TIMES",hl_name(hl.hitter),hl.hits);
    else if(hl.hurt)CARD(40,1,hl.enemy,"PUBLIC ENEMY #1","ONE %s DEALT %d DAMAGE",hl_name(hl.enemy),hl.hurt);
    if(hl.lowRecord>=5*TICRATE)CARD(80,1,MT_PLAYER,"AGAINST ALL ODDS","%d SECONDS BELOW 10 HP",hl.lowRecord/TICRATE);
    if(hl.close)CARD(91,1,MT_CYBORG,"POINT BLANK","YOU SURVIVED A CLOSE RANGE ROCKET");
    if(hl.guardian)CARD(88,0,hl.guardian,"GUARDIAN ANGEL","%s KILLED YOUR ATTACKER",hl_name(hl.guardian));
    if(hl.blast.count>=2){
        int gun=hl.blast.weapon;
        const char *attack=gun==wp_missile?"ROCKET":gun==NUMWEAPONS?"KAMEHAMEHA":
            gun==wp_shotgun||gun==wp_supershotgun?"SHOTGUN BLAST":"SHOT";
        GROUP(92,blast,hl.blast.count==3?"TRIPLE TROUBLE":"ONE SHOT","%d KILLS WITH ONE %s",hl.blast.count,attack);
    }
    if(hl.chain.count>=2)GROUP(94,chain,"CHAIN REACTION","%d KILLS IN ONE BARREL CHAIN",hl.chain.count);
    if(hl.overkill)CARD(76,0,MT_POSSESSED,"OVERKILL","ONE BFG BLAST FOR ONE ZOMBIEMAN");
    if(hl.rush>=6)CARD(69,0,t,"UNSTOPPABLE","%d KILLS WITHIN 10 SECONDS",hl.rush);
    if(hl.cleanMax>=8)CARD(71,0,MT_PLAYER,"UNTOUCHABLE","%d KILLS WITHOUT TAKING DAMAGE",hl.cleanMax);
    if(hl.punch)CARD(100,0,MT_BRUISER,"BARE KNUCKLE","YOU PUNCHED A BARON TO DEATH");
    if(hl.bfg.count>=3)GROUP(87,bfg,"CROWD CONTROL","YOUR BEST BFG SHOT KILLED %d",hl.bfg.count);
    if(hl.last)CARD(82,0,hl.last,"LAST BULLET","YOUR LAST SHELL KILLED THE %s",hl_name(hl.last));
    if(hl.pair.count)GROUP(96,pair,"DOUBLE TROUBLE","TWO CACODEMONS WITH ONE ROCKET");
    if(hl.helpKills>=3)CARD(86,0,hl.helper,"EMPLOYEE OF THE MONTH","ONE %s GOT %d KILLS",hl_name(hl.helper),hl.helpKills);
    else if(hl.infights>=2)CARD(55,0,MT_TROOP,"FRIENDLY FIRE","MONSTERS KILLED %d OF THEIR OWN",hl.infights);
    if(hl.self>hl.hurt&&hl.self>0)CARD(74,1,MT_PLAYER,"WORST ENEMY","YOU DEALT YOURSELF %d DAMAGE",hl.self);
    if(hl.locks>=3)CARD(75,1,MT_PLAYER,"PROFESSIONAL DOOR TESTER","%d ATTEMPTS AT LOCKED DOORS",hl.locks);
    if(hl.missMax>=10)CARD(65,1,MT_CHAINGUN,"TRIGGER HAPPY","%d BULLETS WITHOUT HITTING A MONSTER",hl.missMax);
    if(hl.barrel)CARD(58,1,MT_BARREL,"BARREL INSPECTOR","A BARREL EXPLODED TOO CLOSE TO YOU");
    if(hl.splats>=100)CARD(48,1,t?t:MT_PLAYER,"JANITOR NEEDED","YOU LEFT %d BLOOD MARKS",hl.splats);
    if(hl.crowd>=12)CARD(64,1,MT_TROOP,"WRONG NEIGHBORHOOD","%d MONSTERS ALERTED IN 5 SECONDS",hl.crowd);
    if(hl.waste)CARD(70,1,MT_MISC25,"WASTE OF PLASMA","A BFG SHOT MISSED EVERY MONSTER");
    int variety=0;
    for(int i=0;i<NUMWEAPONS;i++)if(hl.weapons[i])variety++;
    if(hl.clutch)CARD(98,2,hl.clutch,"STILL STANDING","WITH 1 HP YOU KILLED THE %s",hl_name(hl.clutch));
    if(hl.revenge)CARD(64,1,hl.revenge,"RETURN TO SENDER","REVENGE ON THE %s WITHIN 3 SEC",hl_name(hl.revenge));
    if(hl.pistolBoss)CARD(106,2,hl.pistolBoss,"PEASHOOTER","PISTOL KILL ON THE %s",hl_name(hl.pistolBoss));
    if(hl.range>=1024)CARD(73,0,hl.farTarget,"LONG SHOT","%s DOWN FROM %d UNITS",hl_name(hl.farTarget),hl.range);
    if(hl.weapons[wp_chainsaw]>=5)CARD(77,1,MT_MISC26,"LUMBERJACK","%d CHAINSAW KILLS",hl.weapons[wp_chainsaw]);
    if(hl.weapons[wp_fist]>=5 && !hl.punch)CARD(78,0,MT_PLAYER,"FIGHT CLUB","%d KILLS WITH YOUR FISTS",hl.weapons[wp_fist]);
    if(variety>=5)CARD(74,2,MT_PLAYER,"WALKING ARSENAL","KILLS WITH %d DIFFERENT WEAPONS",variety);
    if(!hl.loaded){
        player_t *p=&players[consoleplayer];
        if(totalitems>=5 && p->itemcount>=totalitems)
            CARD(59,0,MT_PLAYER,"CLEAN SWEEP","ALL %d ITEMS COLLECTED",totalitems);
        if(totalsecret>=2 && p->secretcount==totalsecret-1)
            CARD(45,1,MT_PLAYER,"SO CLOSE","YOU MISSED JUST ONE SECRET");
        if(par>0 && ticks==par)CARD(85,2,MT_PLAYER,"RIGHT ON TIME","MATCHED PAR TO THE EXACT TIC");
    }
    if(hl.weapons[w] && !(w==wp_chainsaw && hl.weapons[w]>=5) && !(w==wp_fist && hl.weapons[w]>=5))CARD(25,0,models[w],"FAVORITE WEAPON","%s   %d%% OF YOUR KILLS",guns[w],100*hl.weapons[w]/hl.kills);
    if(t)CARD(28,0,t,"MOST HATED MONSTER","%s   %d KILLED",hl_name(t),hl.byType[t]);
    if(cleared && !alive)CARD(63,0,MT_PLAYER,"MONSTER SLAYER","YOU CLEARED EVERY COUNTED MONSTER");
    if(!hl.loaded&&!hl.damage&&hl.kills)CARD(89,0,MT_PLAYER,"FLAWLESS","NO DAMAGE TAKEN");
    if(secrets)CARD(61,0,MT_PLAYER,"TREASURE HUNTER","ALL SECRETS FOUND");
    if(!hl.loaded&&par-ticks>=TICRATE)CARD(57,0,MT_PLAYER,"SPEED DEMON","%d SECONDS UNDER PAR",(par-ticks)/TICRATE);
    if(hl.recovered)CARD(104,0,MT_MEGA,"SURVIVOR","FROM 1 HP BACK TO 200 HP");
    if(!hl.loaded&&hl.kills>=10&&hl.ammo<=hl.kills)CARD(66,0,MT_CLIP,"AMMO ECONOMIST","%d KILLS USING %d AMMO",hl.kills,hl.ammo);
    if(faster)CARD(79,0,MT_PLAYER,"SPEEDRUNNER","PERSONAL BEST BY %.2F SECONDS",faster/(double)TICRATE);
    if(hl_rescued)CARD(97,2,MT_PLAYER,"SECOND CHANCE","YOU REWOUND YOUR OWN DEATH");
    else if(hl_rewinds)CARD(52,2,MT_PLAYER,"TIME TRAVELLER","REWINDS USED   %d",hl_rewinds);
    if(hl.bullet>=2)CARD(83,2,t,"MATRIX","%d KILLS IN BULLET TIME",hl.bullet);
    if(hl.lamp>=3)CARD(67,2,t,"LIGHTS OUT","%d KILLS WITH YOUR HEADLAMP ON",hl.lamp);
    if(hl.pressure>=8*TICRATE)CARD(68,2,MT_PLAYER,"ADAPT OR DIE","%d SECONDS AT MAXIMUM AI PRESSURE",hl.pressure/TICRATE);
    if(hl.dodged)CARD(95,2,MT_CYBORG,"ROCKET RAIN SURVIVOR","YOU DODGED AN ENTIRE ROCKET VOLLEY");
    if(hl.jump)CARD(90,2,MT_TROOP,"COUNTERATTACK","YOU KILLED AN IMP MID LEAP");
    if(hl.kame)CARD(102,2,MT_SKULL,"ABSOLUTELY UNNECESSARY","KAMEHAMEHA ON A SINGLE LOST SOUL");
    if(!hl.kills && !hl.damage && !hl.infights && !hl.serial && !hl.melee && !hl_count)
        CARD(15,0,MT_PLAYER,"NOTHING TO SEE HERE","ALL QUIET FOR %d:%02d",hl.clock/TICRATE/60,hl.clock/TICRATE%60);
    else if(hl_count<3 && (hl.kills||hl.damage||hl.serial||hl.melee) &&
            (!hl_count || hl_cards[0].rank<=40))
        CARD(19,0,MT_PLAYER,"ANOTHER DAY AT THE OFFICE","%d KILLS   %d DAMAGE TAKEN",hl.kills,hl.damage);
    if(!hl_count)CARD(1,0,MT_PLAYER,"MISSION COMPLETE","EXIT REACHED IN %d:%02d",hl.clock/TICRATE/60,hl.clock/TICRATE%60);
#undef CARD
#undef GROUP
    for(int i=0;i<hl_count;i++)strcpy(hl_previous[i],hl_cards[i].title);
}
int HL_CanShow(void){
    return hl.active && !netgame && !demoplayback && !demorecording &&
           !RunReplay_Playing() && HL_Enabled && HL_Enabled();
}
void HL_Build(void){
    hl_count=0;
    if(!HL_CanShow())return;
    player_t *p=&players[consoleplayer];
    hl_choose(leveltime,wminfo.partime,totalkills>0&&p->killcount>=totalkills,
        totalsecret>0&&p->secretcount>=totalsecret,hl_record(leveltime));
}
