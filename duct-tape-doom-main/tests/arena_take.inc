// Record actual simulation ticks, including normal attack and impact callbacks.
// Only choose the opening state and a reproducible seed; no scripted movement.
static int arenaShots,arenaFires,arenaEffects,arenaDust,airborneShots;
static void (*arenaFlash)(mobj_t*,int,int);
static void (*arenaFX)(const mobj_t*,int);
static void observeArenaShot(mobj_t *m,int w,int type){
    if(m==aggressiveTestActor){++arenaShots;if(m->z>m->floorz)++airborneShots;}
    if(arenaFlash)arenaFlash(m,w,type);
}
static void observeArenaFX(const mobj_t *m,int fx){
    ++arenaEffects;
    if(fx==AX_FIRE && m->type==MT_FIRE)++arenaFires;
    if(fx==AX_STOMP || fx==AX_SLAM)++arenaDust;
    if(arenaFX)arenaFX(m,fx);
}
static mobj_t *arenaAlly(int type,int x,int y){
    mobj_t *m=P_SpawnMobj(x*FRACUNIT,y*FRACUNIT,ONFLOORZ,type);
    m->target=players[0].mo;m->angle=ANG180;m->reactiontime=0;
    return m;
}
static void arenaGroup(void){
    extern int prndindex;
    extern void A_Chase(mobj_t*);
    extern boolean P_CheckMissileRange(mobj_t*);
    mobj_t *front=arenaAlly(MT_TROOP,60,0);
    mobj_t *rear=arenaAlly(MT_TROOP,112,0);
    prndindex=0;A_Chase(front);
    if(front->momx>=0 || !front->adaptive.delay) I_Error("Imp separation failed");
    if(P_CheckMissileRange(rear) || !rear->momy) I_Error("Firing lane blocked");
    mobj_t *pinky=arenaAlly(MT_SERGEANT,100,90);
    prndindex=0;A_Chase(pinky);
    if(pinky->momx>=0 || !pinky->adaptive.delay) I_Error("Pinky advance failed");
    mobj_t *first=arenaAlly(MT_SKULL,42,-120);
    mobj_t *second=arenaAlly(MT_SKULL,122,-120);
    P_SetMobjState(first,S_SKULL_ATK1);
    if(P_CheckMissileRange(second)) I_Error("Skulls did not stagger");
    mobj_t *s=arenaAlly(MT_SHADOWS,-20,125);
    prndindex=11;A_Chase(s);
    for(int i=0;i<14;i++)P_AdaptiveThink(s);
    if(!P_AdaptiveCloaked(s))I_Error("Spectre failed to hide");
    s->momx=FRACUNIT;P_AdaptiveThink(s);
    if(P_AdaptiveCloaked(s))I_Error("Spectre stayed hidden");
    P_SetAdaptiveAI(0);
    if(front->adaptive.delay || rear->adaptive.delay || first->adaptive.move) I_Error("AI disable failed");
    puts("ARENA group tactics passed");fflush(stdout);I_Quit();
}
#ifdef DOOM_RENDER3D
static void recordArenaView(int n,int t,float x,float y,float z){
    extern void D_Display(void);
    extern int director_watch,director_count;
    extern struct ArenaCamera {float x,y,z;} director_cameras[32];
    director_watch=director_count=1;
    director_cameras[0].x=x;director_cameras[0].y=y;director_cameras[0].z=z;
    static char path[96];
    snprintf(path,sizeof(path),"take%02d-%03d.png",n,t);
    I_Render3DStartFrame();I_Render3DScreenshotTo(path);D_Display();
}
#endif
static int arenaVoxelCyber(void){return 1;}
static void checkBarrelShots(player_t *p){
    P_SetAdaptiveAI(0);
    R_VoxelCyber=arenaVoxelCyber;
    mobj_t *boss=arenaAlly(MT_CYBORG,220,0);
    mobj_t *r=P_SpawnMissile(boss,p->mo,MT_ROCKET);
    if(!(r->flags&MF_MISSILE) || r->y>-25*FRACUNIT || r->z<55*FRACUNIT)
        I_Error("Direct shot missed barrel");
    fixed_t vx=r->momx,vy=r->momy,vz=r->momz;
    double travel=(p->mo->x-(double)r->x)/vx;
    if(fabs(r->y+travel*vy-p->mo->y)>FRACUNIT ||
       fabs(r->z+travel*vz-(p->mo->z+p->mo->height/2))>FRACUNIT)
        I_Error("Rocket not aimed at player");
    for(int t=0;t<10;t++){
        ++gametic;P_Ticker();
        if(r->momx!=vx || r->momy!=vy || r->momz!=vz)I_Error("Rocket changed course");
    }
    boss->angle=0;
    P_TeleportMove(boss,478*FRACUNIT,0);
    mobj_t aim=*p->mo;aim.x=600*FRACUNIT;
    r=P_SpawnMissile(boss,&aim,MT_ROCKET);
    if((r->flags&MF_MISSILE) || r->x>=512*FRACUNIT)I_Error("Barrel crossed arena wall");
    puts("ARENA barrel launch, fixed heading, target intercept and wall passed");fflush(stdout);
    I_Quit();
}
static void arenaTake(int n){
    extern int prndindex;
    extern void D_Display(void);
    extern void A_Chase(mobj_t*);
    static const struct {mobjtype_t type; int range,seed,ticks;} take[]={
        {MT_SHOTGUY,268,0,31},{MT_CHAINGUY,288,0,38},{MT_SHADOWS,118,0,28},
        {MT_SKULL,305,0,28},{MT_KNIGHT,165,0,30},{MT_BRUISER,236,0,38},
        {MT_UNDEAD,302,1,39},{MT_UNDEAD,302,11,40},
        {MT_FATSO,320,1,81},{MT_FATSO,320,0,86},
        {MT_BABY,314,0,45},{MT_BABY,208,0,43},
        {MT_PAIN,315,0,34},{MT_VILE,290,0,89},
        {MT_CYBORG,158,0,28},{MT_CYBORG,340,0,66},{MT_SPIDER,340,0,50},
        {MT_CYBORG,340,11,106}
    };
    if(n<0 || n>24 || !p_attackarena) I_Error("Attack Arena or take missing");
    player_t *p=&players[0];p->cheats|=CF_GODMODE;
    P_SetAdaptiveAI(1);P_AdaptiveTick();
    if(P_AdaptiveLevel()!=2)I_Error("Arena did not reach level two");
    if(n==20){
#ifdef DOOM_RENDER3D
        extern void D_Display(void);
        I_Render3DStartFrame();I_Render3DScreenshotTo("gallery.png");D_Display();
#endif
        int count=0;
        for(int i=0;i<numlines;i++){
            line_t *l=&lines[i];const char *name;
            int type=P_ArenaButton(l,&name);
            if(type<0)continue;
            fixed_t x=l->v1->x+l->dx/2,y=l->v1->y+l->dy/2;
            if(!P_TeleportMove(p->mo,x+l->dy/2,y-l->dx/2))I_Error("Gallery approach blocked");
            p->mo->angle=R_PointToAngle2(p->mo->x,p->mo->y,x,y);
            P_UseLines(p);
            mobj_t *m=(mobj_t*)thinkercap.prev->prev;
            if(m->type!=type || m->target!=p->mo)I_Error("Wrong arena spawn for %s",name);
            printf("BUTTON %s %d\n",name,m->info->doomednum);++count;
            P_RemoveMobj(m);
            for(int j=0;j<40;j++){++gametic;P_Ticker();}
        }
        if(count!=17)I_Error("Expected 17 arena buttons, found %d",count);
        // The last panel is still in reach. Use one smaller monster switch
        // repeatedly without advancing time, so every pad remains occupied.
        for(int i=0;i<numlines;i++){
            line_t *l=&lines[i];
            if(P_ArenaButton(l,NULL)!=MT_TROOP)continue;
            fixed_t x=l->v1->x+l->dx/2,y=l->v1->y+l->dy/2;
            if(!P_TeleportMove(p->mo,x+l->dy/2,y-l->dx/2))I_Error("Imp switch blocked");
            p->mo->angle=R_PointToAngle2(p->mo->x,p->mo->y,x,y);
            int before=totalkills;
            for(int j=0;j<6;j++)P_UseLines(p);
            if(totalkills!=before+6)I_Error("Repeated spawn failed");
            P_UseLines(p);
            if(totalkills!=before+6 || !p->message || strcmp(p->message,"SPAWN PADS BLOCKED"))
                I_Error("Blocked pad guard failed");
            puts("ARENA six occupied pads passed");
        }
        puts("ARENA all 17 spawn switches passed");fflush(stdout);I_Quit();return;
    }
    P_TeleportMove(p->mo,-144*FRACUNIT,0);p->mo->angle=0;
    if(n==24){
        static const int types[]={MT_FATSO,MT_UNDEAD,MT_BABY,MT_TROOP,MT_BRUISER,MT_KNIGHT,
            MT_HEAD,MT_PAIN,MT_POSSESSED,MT_SHOTGUY,MT_CHAINGUY,MT_SPIDER,MT_WOLFSS};
        static const int ammo[]={MT_FATSHOT,MT_TRACER,MT_ARACHPLAZ,MT_TROOPSHOT,
            MT_BRUISERSHOT,MT_BRUISERSHOT,MT_HEADSHOT};
        P_SetAdaptiveAI(0);
        if(P_MuzzleMask()!=8191)I_Error("Missing VoxelDoom firing frames %d",P_MuzzleMask());
        for(int i=0;i<13;i++){
            mobj_t *actor=arenaAlly(types[i],0,0);
            fixed_t x,y,z;
            if(!P_MonsterMuzzle(actor,-1,&x,&y,&z))I_Error("Missing muzzle %d",i);
            if(i<7){
                mobj_t *s=P_SpawnMissile(actor,p->mo,ammo[i]);
                if(!(s->flags&MF_MISSILE) || s->x-(s->momx>>1)!=x ||
                   s->y-(s->momy>>1)!=y || s->z-(s->momz>>1)!=z)I_Error("Wrong origin %d",i);
                P_RemoveMobj(s);
            }else if(i>7){
                fixed_t a=0,b=0,c=0;
                if(!P_PeekShotOrigin(actor,&a,&b,&c) || a!=x || b!=y || c!=z)I_Error("Wrong gun %d",i);
            }
            P_RemoveMobj(actor);
        }
        extern void A_PainShootSkull(mobj_t*,angle_t);
        mobj_t *pain=arenaAlly(MT_PAIN,0,0);
        for(unsigned j=0;j<8;j++){
            A_PainShootSkull(pain,j*ANG45);
            mobj_t *skull=(mobj_t*)thinkercap.prev;
            if(skull->type!=MT_SKULL || skull->health<=0 || !(skull->flags&MF_SKULLFLY))
                I_Error("Pain Elemental spawn blocked at %d",j);
            P_RemoveMobj(skull);
        }
        P_RemoveMobj(pain);
        mobj_t *boss=arenaAlly(MT_FATSO,0,0);
        P_SetMobjState(boss,S_FATT_ATK1);
        int pairs=0;
        for(int t=0;t<80;t++){
            thinker_t *prev=thinkercap.prev;
            ++gametic;P_Ticker();
            if(prev!=thinkercap.prev){
                mobj_t *b=(mobj_t*)thinkercap.prev;
                if(b->type==MT_FATSHOT){
                    mobj_t *a=(mobj_t*)b->thinker.prev;
                    if(a->type!=MT_FATSHOT || abs(a->y-b->y)<45*FRACUNIT)
                        I_Error("Mancubus barrels overlapped");
                    ++pairs;printf("PAIR %d separation %d\n",pairs,abs(a->y-b->y)/FRACUNIT);
                }
            }
#ifdef DOOM_RENDER3D
            if(!getenv("TUIN_NO_CAPTURE"))recordArenaView(n,t,-134,-65,53);
#endif
            if(pairs==3 && t>65)break;
        }
        if(pairs!=3)I_Error("Expected three cannon pairs, got %d",pairs);
        R_VoxelFramePresent=NULL;
        fixed_t x,y,z;
        if(P_MonsterMuzzle(boss,1,&x,&y,&z))I_Error("Voxel muzzle leaked into sprites");
        puts("ARENA all voxel origins and three pairs passed");fflush(stdout);I_Quit();return;
    }
    if(n==23){checkBarrelShots(p);return;}
    if(n==21 || n==22){
        P_SetAdaptiveAI(0);
        mobj_t *boss=arenaAlly(MT_CYBORG,0,0);
        P_SetMobjState(boss,S_CYBER_ATK1);
        for(int t=0;t<12;t++){
#ifdef DOOM_RENDER3D
            recordArenaView(n,t,n==21?-180.f:-50.f,n==21?0.f:-154.f,57.f);
#endif
            ++gametic;P_Ticker();
        }
        puts("ARENA normal Cyberdemon launch");I_Quit();return;
    }
    if(n==18){arenaGroup();return;}
    if(n==17 || n==19){
        for(thinker_t *th=thinkercap.next;th!=&thinkercap;th=th->next)
            if(th->function.acp1==(actionf_p1)P_MobjThinker && ((mobj_t*)th)->type==MT_SUPERSHOTGUN)
                P_RemoveMobj((mobj_t*)th);
    }
    if(n==19){
        freeaim=true;
        for(int t=0;t<45;t++){
            if(t==0 || t==24){
                tourpitch=t==0?.72f:-.19f;
                P_SpawnPlayerMissile(p->mo,MT_ROCKET);
                mobj_t *r=(mobj_t*)thinkercap.prev;
                if(r->type!=MT_ROCKET || (t==0?r->momz<=0:r->momz>=0))I_Error("Player rocket pitch failed");
            }
#ifdef DOOM_RENDER3D
            if(!getenv("TUIN_NO_CAPTURE")){
                recordArenaView(n,t,-58,-205,88);
            }
#endif
            ++gametic;P_Ticker();
        }
        puts("ARENA player rocket pitch passed");fflush(stdout);I_Quit();return;
    }
    mobj_t *m=P_SpawnMobj(p->mo->x+take[n].range*FRACUNIT,0,ONFLOORZ,take[n].type);
    if(!P_CheckPosition(m,m->x,m->y)||!P_CheckSight(m,p->mo)) I_Error("Blocked arena placement");
    m->target=p->mo;m->angle=ANG180;m->reactiontime=0;
    if(m->type==MT_SKULL || m->type==MT_PAIN) m->z+=42*FRACUNIT;
    aggressiveTestActor=m;
    arenaFlash=R_MuzzleFlash;R_MuzzleFlash=observeArenaShot;
    arenaFX=R_AdaptiveFX;R_AdaptiveFX=observeArenaFX;
    prndindex=take[n].seed;
    if(n==2) P_SetMobjState(m,S_SARG_ATK1);
    else P_SetMobjState(m,m->info->missilestate);
    int peak=0,skulls=0,move=m->adaptive.move;
    if(n==5){
        G_SaveGame(4,"Attack Arena");
        {extern void G_DoSaveGame(void);extern boolean sendsave;sendsave=false;G_DoSaveGame();}
        G_LoadGame("doomsav4.dsg");G_DoLoadGame();remove("doomsav4.dsg");
        m=NULL;
        for(thinker_t *th=thinkercap.next;th!=&thinkercap;th=th->next)
            if(th->function.acp1==(actionf_p1)P_MobjThinker && ((mobj_t*)th)->type==MT_BRUISER)m=(mobj_t*)th;
        if(!m || !move || m->adaptive.move!=move || !m->momz)I_Error("Missing saved slam");
        aggressiveTestActor=m;
    }
    for(int t=0;t<=take[n].ticks;t++){
        // Keep a second attack cycle out of the landing shot.
        if(n==17 && t==62)m->tics+=50;
        int live=0;
        for(thinker_t *th=thinkercap.next;th!=&thinkercap;th=th->next){
            if(th->function.acp1!=(actionf_p1)P_MobjThinker)continue;
            mobj_t *o=(mobj_t*)th;
            if(o->type==MT_SKULL)++live;
            if(o->flags&MF_MISSILE && o->z/FRACUNIT>peak)peak=o->z/FRACUNIT;
        }
        if(live>skulls) skulls=live;
        if(!move)move=m->adaptive.move;
#ifdef DOOM_RENDER3D
        if(!getenv("TUIN_NO_CAPTURE")){
            recordArenaView(n,t,n==17?-130.f:n==16?-190.f:n==14?-235.f:n==2||n==4?-170.f:-125.f,
                            n==17?-295.f:n==16?-330.f:n==14?-292.f:-220.f,
                            n==17?173.f:n==16?194.f:148.f);
        }
#endif
        ++gametic;P_Ticker();
    }
    printf("ARENA %d move=%d shots=%d peak=%d fx=%d slam=%d flames=%d skulls=%d playerX=%d monsterX=%d\n",
       n,move,arenaShots,peak,arenaEffects,arenaDust,arenaFires,skulls,p->mo->x/FRACUNIT,m->x/FRACUNIT);
    fflush(stdout);
    if(n==17 && (peak<130 || arenaShots!=3)) I_Error("Mortar barrage failed");
    if(!arenaEffects || ((n==5||n==14)&&!arenaDust) || (n==13&&arenaFires<3) ||
       (n==12&&skulls<2) || (n==11&&!airborneShots) || (n==10&&arenaShots<5) || (n==7&&peak<72) ||
       (n==6&&arenaShots<2) || (n==14&&p->mo->x>=-144*FRACUNIT))I_Error("Arena special failed %d",n);
    I_Quit();
}
