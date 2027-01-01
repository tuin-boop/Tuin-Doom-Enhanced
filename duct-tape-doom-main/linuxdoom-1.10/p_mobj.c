#include "run_highlights.h"
#include "p_deathpack.h"
#include "p_bosshealth.h"
#include "i_lan.h"
#include "p_arena.h"
// Emacs style mode select   -*- C++ -*- 
//-----------------------------------------------------------------------------
//
// $Id:$
//
// Copyright (C) 1993-1996 by id Software, Inc.
//
// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License
// as published by the Free Software Foundation; either version 2
// of the License, or (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// $Log:$
//
// DESCRIPTION:
//	Moving object handling. Spawn functions.
//
//-----------------------------------------------------------------------------

static const char
rcsid[] = "$Id: p_mobj.c,v 1.5 1997/02/03 22:45:12 b1 Exp $";

#include <stdio.h>
#include <math.h>
#include "i_system.h"
#include "z_zone.h"
#include "m_random.h"

#include "doomdef.h"
#include "p_local.h"
#include "p_tiny.h"
#include "p_solid.h"
#include "p_fluid.h"
#include "m_arcade.h"
#include "p_digwall.h"
#include "sounds.h"

#include "st_stuff.h"
#include "hu_stuff.h"

#include "s_sound.h"

#include "doomstat.h"
#include "r_state.h"


void G_PlayerReborn (int player);
void P_SpawnMapThing (mapthing_t*	mthing);


/* Session actor identities must not depend on heap addresses. The zone-backed
   dictionary and counter are restored with rewind, including removed actors. */
#include "p_run_replay.h"
#include <stdint.h>
typedef struct replay_actor_id_s {struct replay_actor_id_s *next;void *actor;unsigned id;} replay_actor_id_t;
static replay_actor_id_t *replayActorIds[1024];
static unsigned replayActorSerial,replayActorNext;
void RunReplay_ResetActorIds(void){memset(replayActorIds,0,sizeof replayActorIds);replayActorNext=0;replayActorSerial=r_levelserial;}
static void syncReplayActorIds(void){
 if(replayActorSerial!=r_levelserial){memset(replayActorIds,0,sizeof replayActorIds);replayActorNext=0;replayActorSerial=r_levelserial;}
}
unsigned RunReplay_ActorSlot(void *actor,unsigned capacity){
 unsigned bucket=(unsigned)((uintptr_t)actor>>4)%1024;
 if(!RunReplay_Simulating())return (unsigned)(((uintptr_t)actor>>4)%capacity);
 syncReplayActorIds();
 replay_actor_id_t *entry=replayActorIds[bucket];
 while(entry&&entry->actor!=actor)entry=entry->next;
 if(!entry){entry=Z_Malloc(sizeof(*entry),PU_LEVEL,NULL);entry->actor=actor;entry->id=replayActorNext++;entry->next=replayActorIds[bucket];replayActorIds[bucket]=entry;}
 return entry->id%capacity;
}
void RunReplay_ForgetActor(void *actor){
 syncReplayActorIds();unsigned bucket=(unsigned)((uintptr_t)actor>>4)%1024;
 replay_actor_id_t **link=&replayActorIds[bucket];
 while(*link){replay_actor_id_t *entry=*link;if(entry->actor==actor){*link=entry->next;Z_Free(entry);return;}link=&entry->next;}
}

//
// P_SetMobjState
// Returns true if the mobj is still present.
//
int test;

boolean
P_SetMobjState
( mobj_t*	mobj,
  statenum_t	state )
{
    state_t*	st;

    do
    {
	if (state == S_NULL)
	{
	    mobj->state = (state_t *) S_NULL;
	    P_RemoveMobj (mobj);
	    return false;
	}

	st = &states[state];
	mobj->state = st;
	mobj->tics = P_BossStateTics(mobj,state,P_AggressiveStateTics(mobj,state,st->tics));
	mobj->sprite = st->sprite;
	mobj->frame = st->frame;

	// Modified handling.
	// Call action functions when the state is set
	if (st->action.acp1 && !P_FluidChase(mobj,st->action.acp1))		
	    st->action.acp1(mobj);
        if(p_adaptiveai && mobj->state==st && (mobj->flags&MF_COUNTKILL || mobj->type==MT_SKULL)) P_AdaptiveAttackFrame(mobj,state);
	
	state = st->nextstate;
    } while (!mobj->tics);
				
    return true;
}


//
// P_ExplodeMissile  
//
void P_ExplodeMissile (mobj_t* mo)
{
    extern int P_DigImpact(mobj_t*);
    P_DigImpact(mo);
    if (R_RocketImpact && (mo->flags & MF_MISSILE))
        R_RocketImpact(mo);
    mo->momx = mo->momy = mo->momz = 0;

    P_SetMobjState (mo, mobjinfo[mo->type].deathstate);
    P_AggressiveImpact(mo);

    mo->tics -= P_Random()&3;

    if (mo->tics < 1)
	mo->tics = 1;

    mo->flags &= ~MF_MISSILE;

    if (mo->info->deathsound)
	S_StartSound (mo, mo->info->deathsound);
}



// Saved in existing missile-only counters: no save-format or actor-size change.
void P_CheckMissileSpawn(mobj_t *th);
#define ROMERO_STUCK (-32001)
#define ROMERO_CHILD (-32002)
int P_RomeroStick(mobj_t *mo,float nx,float ny,float nz) {
    if(netgame||demoplayback||demorecording||mo->type!=MT_ROCKET||!(mo->flags&MF_MISSILE)
       ||mo->threshold==ROMERO_CHILD||mo->threshold==ROMERO_STUCK||fabs(nz)>.65f
       ||!mo->target||!mo->target->player||!(mo->target->player->cheats&CF_ROMERO))return 0;
    // movedir is unused by missiles; store the outward normal as a fine angle.
    mo->movedir=(int)(atan2(ny,nx)*FINEANGLES/(2*3.141592653589793));
    mo->movedir&=FINEMASK;mo->threshold=ROMERO_STUCK;mo->reactiontime=TICRATE/2;
    mo->momx=mo->momy=mo->momz=0;mo->flags|=MF_NOGRAVITY;
    return 1;
}
void P_RomeroDrunk(mobj_t *source) {
    double pitch=(freeaim&&source->player&&!netgame&&!demoplayback&&!demorecording)?fmax(-1.55,fmin(1.55,tourpitch)):0;
    fixed_t horizontal=(fixed_t)(cos(pitch)*FRACUNIT),vertical=(fixed_t)(sin(pitch)*FRACUNIT);
    fixed_t x=source->x,y=source->y,z=source->z+32*FRACUNIT;
    P_PeekShotOrigin(source,&x,&y,&z);
    for(int i=0;i<25;++i){
        // Hold a straight launch for half a second before the random steering.
        angle_t a=source->angle;
        mobj_t *c=P_SpawnMobj(x,y,z,MT_ROCKET);
        c->target=source;c->threshold=ROMERO_CHILD;c->reactiontime=TICRATE/2;c->movecount=1;c->angle=a;
        c->momx=FixedMul(FixedMul(c->info->speed,horizontal),finecosine[a>>ANGLETOFINESHIFT]);
        c->momy=FixedMul(FixedMul(c->info->speed,horizontal),finesine[a>>ANGLETOFINESHIFT]);
        c->momz=FixedMul(c->info->speed,vertical);
        P_CheckMissileSpawn(c);
    }
}
static int P_RomeroTick(mobj_t *mo) {
    if(mo->type==MT_ROCKET&&mo->threshold==ROMERO_CHILD&&mo->movecount==1&&(mo->flags&MF_MISSILE)){
        if(--mo->reactiontime<=0){
            mo->reactiontime=3;
            mo->angle+=(angle_t)((int64_t)(P_Random()-128)*0x180000);
            mo->momx=FixedMul(mo->info->speed,finecosine[mo->angle>>ANGLETOFINESHIFT]);
            mo->momy=FixedMul(mo->info->speed,finesine[mo->angle>>ANGLETOFINESHIFT]);
            mo->momz+=(P_Random()-128)*FRACUNIT/48;
            if(mo->momz>10*FRACUNIT)mo->momz=10*FRACUNIT;
            if(mo->momz< -10*FRACUNIT)mo->momz=-10*FRACUNIT;
        }
        return 0;
    }
    int i,normal;fixed_t x,y,z; mobj_t *owner;
    if(mo->type!=MT_ROCKET||mo->threshold!=ROMERO_STUCK)return 0;
    if(--mo->reactiontime>0)return 1;
    normal=mo->movedir&FINEMASK;owner=mo->target;
    x=mo->x+20*finecosine[normal];y=mo->y+20*finesine[normal];z=mo->z;
    // Mark the parent before any impact callback can re-enter explosion logic.
    mo->threshold=ROMERO_CHILD;mo->flags|=MF_MISSILE;
    mo->momx=-20*finecosine[normal];mo->momy=-20*finesine[normal];
    P_ExplodeMissile(mo);
    for(i=0;i<25;++i) {
        double az=(normal*2*3.141592653589793/FINEANGLES)+((i%5)-2)*.48;
        double el=((i/5)-2)*.30;
        mobj_t *child=P_SpawnMobj(x,y,z,MT_ROCKET);
        child->target=owner;child->threshold=ROMERO_CHILD;
        child->angle=(angle_t)(int64_t)(az*4294967296.0/(2*3.141592653589793));
        child->momx=(fixed_t)(child->info->speed*cos(el)*cos(az));
        child->momy=(fixed_t)(child->info->speed*cos(el)*sin(az));
        child->momz=(fixed_t)(child->info->speed*sin(el));
        P_CheckMissileSpawn(child);
    }
    return 1;
}

//
// P_XYMovement  
//
#define STOPSPEED		0x1000
#define FRICTION		0xe800

void P_XYMovement (mobj_t* mo) 
{ 	
    fixed_t 	ptryx;
    fixed_t	ptryy;
    player_t*	player;
    fixed_t	xmove;
    fixed_t	ymove;
    fixed_t friction = FRICTION;
			
    if (!mo->momx && !mo->momy)
    {
	if (mo->flags & MF_SKULLFLY)
	{
	    // the skull slammed into something
	    mo->flags &= ~MF_SKULLFLY;
	    mo->momx = mo->momy = mo->momz = 0;

	    P_SetMobjState (mo, mo->info->spawnstate);
	}
	return;
    }
	
    player = mo->player;
		
    if (mo->momx > MAXMOVE)
	mo->momx = MAXMOVE;
    else if (mo->momx < -MAXMOVE)
	mo->momx = -MAXMOVE;

    if (mo->momy > MAXMOVE)
	mo->momy = MAXMOVE;
    else if (mo->momy < -MAXMOVE)
	mo->momy = -MAXMOVE;
		
    xmove = mo->momx;
    ymove = mo->momy;
	
    do
    {
	if (xmove > MAXMOVE/2 || ymove > MAXMOVE/2)
	{
	    ptryx = mo->x + xmove/2;
	    ptryy = mo->y + ymove/2;
	    xmove >>= 1;
	    ymove >>= 1;
	}
	else
	{
	    ptryx = mo->x + xmove;
	    ptryy = mo->y + ymove;
	    xmove = ymove = 0;
	}
		
	if (!P_TryMove (mo, ptryx, ptryy))
	{
	    if(mo->flags&MF_SKULLFLY)P_TacticsChargeBlocked(mo);
	    // blocked move
	    if (mo->player)
	    {	// try to slide along it
		P_SlideMove (mo);
	    }
	    else if (mo->flags & MF_MISSILE)
	    {
		// explode a missile
		if (ceilingline &&
		    ceilingline->backsector &&
		    ceilingline->backsector->ceilingpic == skyflatnum)
		{
		    // Hack to prevent missiles exploding
		    // against the sky.
		    // Does not handle sky floors.
		    P_RemoveMobj (mo);
		    return;
		}
        {extern int p_missile_hit_actor;
         if(!p_missile_hit_actor&&P_RomeroStick(mo,-finecosine[mo->angle>>ANGLETOFINESHIFT]/(float)FRACUNIT,-finesine[mo->angle>>ANGLETOFINESHIFT]/(float)FRACUNIT,0))return;}
		P_ExplodeMissile (mo);
	    }
	    else
		mo->momx = mo->momy = 0;
	}
    } while (xmove || ymove);
    
    // slow down
    if (player && player->cheats & CF_NOMOMENTUM)
    {
	// debug option for no sliding at all
	mo->momx = mo->momy = 0;
	return;
    }

    if (mo->flags & (MF_MISSILE | MF_SKULLFLY) )
	return; 	// no friction for missiles ever
		
    if (mo->z > mo->floorz)
	return;		// no friction when airborne

    if (mo->flags & MF_CORPSE)
    {
	// do not stop sliding
	//  if halfway off a step with some momentum
	if (mo->momx > FRACUNIT/4
	    || mo->momx < -FRACUNIT/4
	    || mo->momy > FRACUNIT/4
	    || mo->momy < -FRACUNIT/4)
	{
	    if (mo->floorz != mo->subsector->sector->floorheight)
		return;
	}
    }

    if (mo->momx > -STOPSPEED
	&& mo->momx < STOPSPEED
	&& mo->momy > -STOPSPEED
	&& mo->momy < STOPSPEED
	&& (!player
	    || (player->cmd.forwardmove== 0
		&& player->cmd.sidemove == 0 ) ) )
    {
	// if in a walking frame, stop moving
	if ( player&&(unsigned)((player->mo->state - states)- S_PLAY_RUN1) < 4)
	    P_SetMobjState (player->mo, S_PLAY);
	
	mo->momx = 0;
	mo->momy = 0;
    }
    else
    {
        // Only living grounded players receive the tighter movement tuning.
        if (player && player->playerstate == PST_LIVE
            && !(mo->flags & MF_CORPSE) && P_UseResponsiveMovement ())
            friction = (player->cmd.forwardmove || player->cmd.sidemove)
                ? 0xc000 : 0xa000;
	mo->momx = FixedMul (mo->momx, friction);
	mo->momy = FixedMul (mo->momy, friction);
    }
}

//
// P_ZMovement
//
void P_ZMovement (mobj_t* mo)
{
    // An impact can lie below the original sector floor after excavation.
    // Puffs are cosmetic: do not snap them up into a window or down from a rim.
    if(mo->type==MT_PUFF&&SV_MapMode()){mo->z+=mo->momz;return;}
    fixed_t	dist;
    fixed_t	delta;
    
    // check for smooth step up
    if (mo->player && mo->z < mo->floorz)
    {
	mo->player->viewheight -= mo->floorz-mo->z;

	mo->player->deltaviewheight
	    = (VIEWHEIGHT - mo->player->viewheight)>>3;
    }
    
    // adjust height
    mo->z += mo->momz;
	
    if ( mo->flags & MF_FLOAT
	 && mo->target)
    {
	// float down towards target if too close
	if ( !(mo->flags & MF_SKULLFLY)
	     && !(mo->flags & MF_INFLOAT) )
	{
	    dist = P_AproxDistance (mo->x - mo->target->x,
				    mo->y - mo->target->y);
	    
	    delta =(mo->target->z + (mo->height>>1)) - mo->z;

	    if (delta<0 && dist < -(delta*3) )
		mo->z -= FLOATSPEED;
	    else if (delta>0 && dist < (delta*3) )
		mo->z += FLOATSPEED;			
	}
	
    }
    
    // clip movement
    if (mo->z <= mo->floorz)
    {
        if(mo->flags&MF_MISSILE)P_GlobalDigFlatImpact(mo,0);
	// hit the floor

	// Note (id):
	//  somebody left this after the setting momz to 0,
	//  kinda useless there.
	if (mo->flags & MF_SKULLFLY)
	{
	    // the skull slammed into something
	    mo->momz = -mo->momz;
	}
	
	if (mo->momz < 0)
	{
	    if (mo->player
		&& mo->momz < -GRAVITY*8
		&& !P_Flying ())
	    {
		// Squat down.
		// Decrease viewheight for a moment
		// after hitting the ground (hard),
		// and utter appropriate sound.
		mo->player->deltaviewheight = mo->momz>>3;
		S_StartSound (mo, sfx_oof);
	    }
	    mo->momz = 0;
	}
	mo->z = mo->floorz;

	if ( (mo->flags & MF_MISSILE)
	     && !(mo->flags & MF_NOCLIP) )
	{
	    P_ExplodeMissile (mo);
	    return;
	}
    }
    else if (! (mo->flags & MF_NOGRAVITY) )
    {
	if (mo->momz == 0)
	    mo->momz = -GRAVITY*2/(P_TinyActor(mo)?TINY_FACTOR:1);
	else
	    mo->momz -= GRAVITY/(P_TinyActor(mo)?TINY_FACTOR:1);
    }
	
    if (mo->z + mo->height > mo->ceilingz)
    {
        if(mo->flags&MF_MISSILE)P_GlobalDigFlatImpact(mo,1);
	// hit the ceiling
	if (mo->momz > 0)
	    mo->momz = 0;
	{
	    mo->z = mo->ceilingz - mo->height;
	}

	if (mo->flags & MF_SKULLFLY)
	{	// the skull slammed into something
	    mo->momz = -mo->momz;
	}
	
	if ( (mo->flags & MF_MISSILE)
	     && !(mo->flags & MF_NOCLIP) )
	{
	    P_ExplodeMissile (mo);
	    return;
	}
    }
} 



//
// P_NightmareRespawn
//
void
P_NightmareRespawn (mobj_t* mobj)
{
    fixed_t		x;
    fixed_t		y;
    fixed_t		z; 
    subsector_t*	ss; 
    mobj_t*		mo;
    mapthing_t*		mthing;
		
    x = mobj->spawnpoint.x << FRACBITS; 
    y = mobj->spawnpoint.y << FRACBITS; 

    // somthing is occupying it's position?
    if (!P_CheckPosition (mobj, x, y) ) 
	return;	// no respwan

    // spawn a teleport fog at old spot
    // because of removal of the body?
    mo = P_SpawnMobj (mobj->x,
		      mobj->y,
		      mobj->subsector->sector->floorheight , MT_TFOG); 
    // initiate teleport sound
    S_StartSound (mo, sfx_telept);

    // spawn a teleport fog at the new spot
    ss = R_PointInSubsector (x,y); 

    mo = P_SpawnMobj (x, y, ss->sector->floorheight , MT_TFOG); 

    S_StartSound (mo, sfx_telept);

    // spawn the new monster
    mthing = &mobj->spawnpoint;
	
    // spawn it
    if (mobj->info->flags & MF_SPAWNCEILING)
	z = ONCEILINGZ;
    else
	z = ONFLOORZ;

    // inherit attributes from deceased one
    mo = P_SpawnMobj (x,y,z, mobj->type);
    mo->spawnpoint = mobj->spawnpoint;	
    mo->angle = (angle_t)ANG45 * (mthing->angle / 45);

    if (mthing->options & MTF_AMBUSH)
	mo->flags |= MF_AMBUSH;

    mo->reactiontime = 18;
	
    // remove the old monster,
    P_RemoveMobj (mobj);
}


//
// P_MobjThinker
//
void P_MobjThinker (mobj_t* mobj)
{
    if(P_BossHidden(mobj))return;
    if(P_RomeroTick(mobj))return;
    if(SV_Active()){SV_Refresh(mobj);SV_Missile(mobj);}else P_GlobalDigRefreshHeights(mobj);
    if(mobj->type==MT_ROCKET&&mobj->threshold==ROMERO_STUCK)return;
    if(p_adaptiveai) P_AdaptiveThink(mobj);
    P_TacticsTick(mobj);
    P_FluidTick(mobj);
    // momentum movement
    if (mobj->momx
	|| mobj->momy
	|| (mobj->flags&MF_SKULLFLY) )
    {
	P_XYMovement (mobj);

	// FIXME: decent NOP/NULL/Nil function pointer please.
	if (mobj->thinker.function.acv == (actionf_v) (-1))
	    return;		// mobj was removed
    }
    if ( (mobj->z != mobj->floorz)
	 || mobj->momz )
    {
	P_ZMovement (mobj);
	
	// FIXME: decent NOP/NULL/Nil function pointer please.
	if (mobj->thinker.function.acv == (actionf_v) (-1))
	    return;		// mobj was removed
    }

    
    // cycle through states,
    // calling action functions at transitions
    if (mobj->tics != -1)
    {
	mobj->tics--;
		
	// you can cycle through multiple states in a tic
	if (!mobj->tics)
	    if (!P_SetMobjState (mobj, mobj->state->nextstate) )
		return;		// freed itself
    }
    else
    {
	// check for nightmare respawn
	if (! (mobj->flags & MF_COUNTKILL) )
	    return;

	if (!respawnmonsters)
	    return;

	mobj->movecount++;

	if (mobj->movecount < 12*35)
	    return;

	if ( leveltime&31 )
	    return;

	if (P_Random () > 4)
	    return;

	P_NightmareRespawn (mobj);
    }

}


//
// P_SpawnMobj
//
mobj_t*
P_SpawnMobj
( fixed_t	x,
  fixed_t	y,
  fixed_t	z,
  mobjtype_t	type )
{
    mobj_t*	mobj;
    state_t*	st;
    mobjinfo_t*	info;
	
    mobj = Z_Malloc (sizeof(*mobj), PU_LEVEL, NULL);
    memset (mobj, 0, sizeof (*mobj));
    info = &mobjinfo[type];
	
    mobj->type = type;
    mobj->info = info;
    mobj->x = x;
    mobj->y = y;
    mobj->radius = info->radius;
    mobj->height = info->height;
    mobj->flags = info->flags;
    mobj->health = info->spawnhealth;

    if (gameskill != sk_nightmare)
	mobj->reactiontime = info->reactiontime;
    
    mobj->lastlook = P_Random () % MAXPLAYERS;
    // do not set the state with P_SetMobjState,
    // because action routines can not be called yet
    st = &states[info->spawnstate];

    mobj->state = st;
    mobj->tics = st->tics;
    mobj->sprite = st->sprite;
    mobj->frame = st->frame;

    // set subsector and/or block links
    P_SetThingPosition (mobj);
	
    mobj->floorz = mobj->subsector->sector->floorheight;
    mobj->ceilingz = mobj->subsector->sector->ceilingheight;

    if (z == ONFLOORZ)
	mobj->z = mobj->floorz;
    else if (z == ONCEILINGZ)
	mobj->z = mobj->ceilingz - mobj->info->height;
    else 
	mobj->z = z;

    mobj->thinker.function.acp1 = (actionf_p1)P_MobjThinker;
	
    P_AddThinker (&mobj->thinker);

    return mobj;
}


//
// P_RemoveMobj
//
mapthing_t	itemrespawnque[ITEMQUESIZE];
int		itemrespawntime[ITEMQUESIZE];
int		iquehead;
int		iquetail;


void P_RemoveMobj (mobj_t* mobj)
{
    P_DeathPackRemove(mobj);
    P_ArenaForgetMonster(mobj);
    HL_Remove(mobj);
    Arcade_RemoveProjectile(mobj);
    P_TacticsRemove(mobj);
    P_AggressiveRemove(mobj);
    P_FluidRemove(mobj);
    RunReplay_ForgetActor(mobj);
    if ((mobj->flags & MF_SPECIAL)
	&& !(mobj->flags & MF_DROPPED)
	&& (mobj->type != MT_INV)
	&& (mobj->type != MT_INS))
    {
	itemrespawnque[iquehead] = mobj->spawnpoint;
	itemrespawntime[iquehead] = leveltime;
	iquehead = (iquehead+1)&(ITEMQUESIZE-1);

	// lose one off the end?
	if (iquehead == iquetail)
	    iquetail = (iquetail+1)&(ITEMQUESIZE-1);
    }
	
    // unlink from sector and block lists
    P_UnsetThingPosition (mobj);
    
    // stop any playing sound
    S_StopSound (mobj);
    
    // free block
    P_RemoveThinker ((thinker_t*)mobj);
}




//
// P_RespawnSpecials
//
void P_RespawnSpecials (void)
{
    fixed_t		x;
    fixed_t		y;
    fixed_t		z;
    
    subsector_t*	ss; 
    mobj_t*		mo;
    mapthing_t*		mthing;
    
    int			i;

    // only respawn items in deathmatch
    if (deathmatch != 2)
	return;	// 

    // nothing left to respawn?
    if (iquehead == iquetail)
	return;		

    // wait at least 30 seconds
    if (leveltime - itemrespawntime[iquetail] < 30*35)
	return;			

    mthing = &itemrespawnque[iquetail];
	
    x = mthing->x << FRACBITS; 
    y = mthing->y << FRACBITS; 
	  
    // spawn a teleport fog at the new spot
    ss = R_PointInSubsector (x,y); 
    mo = P_SpawnMobj (x, y, ss->sector->floorheight , MT_IFOG); 
    S_StartSound (mo, sfx_itmbk);

    // find which type to spawn
    for (i=0 ; i< NUMMOBJTYPES ; i++)
    {
	if (mthing->type == mobjinfo[i].doomednum)
	    break;
    }
    
    // spawn it
    if (mobjinfo[i].flags & MF_SPAWNCEILING)
	z = ONCEILINGZ;
    else
	z = ONFLOORZ;

    mo = P_SpawnMobj (x,y,z, i);
    mo->spawnpoint = *mthing;	
    mo->angle = (angle_t)ANG45 * (mthing->angle / 45);

    // pull it from the que
    iquetail = (iquetail+1)&(ITEMQUESIZE-1);
}




//
// P_SpawnPlayer
// Called when a player is spawned on the level.
// Most of the player structure stays unchanged
//  between levels.
//
void P_SpawnPlayer (mapthing_t* mthing)
{
    player_t*		p;
    fixed_t		x;
    fixed_t		y;
    fixed_t		z;

    mobj_t*		mobj;

    int			i;

    // not playing?
    if (!playeringame[mthing->type-1])
	return;					
		
    p = &players[mthing->type-1];

    if (p->playerstate == PST_REBORN)
	G_PlayerReborn (mthing->type-1);

    x 		= mthing->x << FRACBITS;
    y 		= mthing->y << FRACBITS;
    z		= ONFLOORZ;
    mobj	= P_SpawnMobj (x,y,z, MT_PLAYER);

    // set color translations for player sprites
    if (mthing->type > 1)		
	mobj->flags |= (mthing->type-1)<<MF_TRANSSHIFT;
		
    mobj->angle	= (angle_t)ANG45 * (mthing->angle / 45);
    mobj->player = p;
    mobj->health = p->health;

    p->mo = mobj;
    p->playerstate = PST_LIVE;	
    p->refire = 0;
    p->message = NULL;
    p->damagecount = 0;
    p->bonuscount = 0;
    p->extralight = 0;
    p->fixedcolormap = 0;
    p->viewheight = VIEWHEIGHT;
    P_TinyRelease();

    {extern void P_DigSetupPlayer(player_t*);P_DigSetupPlayer(p);SV_Player(p);}
    // setup gun psprite
    P_SetupPsprites (p);
    
    // give all cards in death match mode
    if (deathmatch)
	for (i=0 ; i<NUMCARDS ; i++)
	    p->cards[i] = true;
			
    if (mthing->type-1 == consoleplayer)
    {
	// wake up the status bar
	ST_Start ();
	// wake up the heads up text
	HU_Start ();		
    }
}


//
// P_SpawnMapThing
// The fields of the mapthing should
// already be in host byte order.
//
void P_SpawnMapThing (mapthing_t* mthing)
{
    int			i;
    int			bit;
    mobj_t*		mobj;
    fixed_t		x;
    fixed_t		y;
    fixed_t		z;
		
    // count deathmatch start positions
    if (mthing->type == 11)
    {
	if (deathmatch_p < &deathmatchstarts[10])
	{
	    memcpy (deathmatch_p, mthing, sizeof(*mthing));
	    deathmatch_p++;
	}
	return;
    }
	
    // check for players specially
    if (mthing->type <= 4)
    {
	// save spots for respawning in network games
	playerstarts[mthing->type-1] = *mthing;
	if (!deathmatch)
	    P_SpawnPlayer (mthing);

	return;
    }

    // check for apropriate skill level
    if (!netgame && (mthing->options & 16) )
	return;
		
    if (gameskill == sk_baby)
	bit = 1;
    else if (gameskill == sk_nightmare || gameskill == sk_ultraviolence2)
	bit = 4;
    else
	bit = 1<<(gameskill-1);

    if (!(mthing->options & bit) )
	return;
	
    // find which type to spawn
    for (i=0 ; i< NUMMOBJTYPES ; i++)
	if (mthing->type == mobjinfo[i].doomednum)
	    break;
	
    // Vanilla aborted here; editor-only things in PWADs are skipped instead.
    if (i==NUMMOBJTYPES)
    {
	fprintf (stderr, "P_SpawnMapThing: Unknown type %i at (%i, %i)\n",
		 mthing->type,
		 mthing->x, mthing->y);
	return;
    }
		
    // don't spawn keycards and players in deathmatch
    if (deathmatch && mobjinfo[i].flags & MF_NOTDMATCH)
	return;
		
    // don't spawn any monsters if -nomonsters
    if (nomonsters
	&& ( i == MT_SKULL
	     || (mobjinfo[i].flags & MF_COUNTKILL)) )
    {
	return;
    }
    
    // spawn it
    x = mthing->x << FRACBITS;
    y = mthing->y << FRACBITS;

    if (mobjinfo[i].flags & MF_SPAWNCEILING)
	z = ONCEILINGZ;
    else
	z = ONFLOORZ;
    
    mobj = P_SpawnMobj (x,y,z, i);
    mobj->spawnpoint = *mthing;

    if (mobj->tics > 0)
	mobj->tics = 1 + (P_Random () % mobj->tics);
    if (mobj->flags & MF_COUNTKILL)
	totalkills++;
    if (mobj->flags & MF_COUNTITEM)
	totalitems++;
		
    mobj->angle = (angle_t)ANG45 * (mthing->angle / 45);
    if (mthing->options & MTF_AMBUSH)
	mobj->flags |= MF_AMBUSH;
}



//
// GAME SPAWN FUNCTIONS
//


//
// P_SpawnPuff
//
extern fixed_t attackrange;

void
P_SpawnPuff
( fixed_t	x,
  fixed_t	y,
  fixed_t	z )
{
    mobj_t*	th;
	
    z += ((P_Random()-P_Random())<<10);

    th = P_SpawnMobj (x,y,z, MT_PUFF);
    th->momz = FRACUNIT;
    th->tics -= P_Random()&3;

    if (th->tics < 1)
	th->tics = 1;
	
    // don't make punches spark on the wall
    if (attackrange == MELEERANGE)
	P_SetMobjState (th, S_PUFF3);
}



//
// P_SpawnBlood
// 
mobj_t*
P_SpawnBlood
( fixed_t	x,
  fixed_t	y,
  fixed_t	z,
  int		damage )
{
    mobj_t*	th;
	
    z += ((P_Random()-P_Random())<<10);
    th = P_SpawnMobj (x,y,z, MT_BLOOD);
    th->momz = FRACUNIT*2;
    th->tics -= P_Random()&3;

    if (th->tics < 1)
	th->tics = 1;
		
    if (damage <= 12 && damage >= 9)
	P_SetMobjState (th,S_BLOOD2);
    else if (damage < 9)
	P_SetMobjState (th,S_BLOOD3);
    return th;
}



//
// P_CheckMissileSpawn
// Moves the missile forward a bit
//  and possibly explodes it right there.
//
// Local muzzle positions in VoxelDoom v2.4 map units. Positive lateral
// offsets point to the actor's left. Keep the replay bit order stable.
int (*R_VoxelFramePresent)(const char *key);
// Only valid inside the synchronous muzzle callback.
int p_flashPort;
static const struct {int type;const char *frame;int forward,left,height;} sockets[]={
    {MT_FATSO,"FATTH",28,32,23}, {MT_UNDEAD,"SKELK",17,14,57},
    {MT_BABY,"BSPIG",24,0,20}, {MT_TROOP,"TROOG",42,5,39},
    {MT_BRUISER,"BOSSG",26,12,56}, {MT_KNIGHT,"BOS2G",23,18,56},
    {MT_HEAD,"HEADD",32,0,24}, {MT_PAIN,"PAINF",33,0,25},
    {MT_POSSESSED,"POSSF",25,-8,35}, {MT_SHOTGUY,"SPOSF",31,-7,35},
    {MT_CHAINGUY,"CPOSF",29,-12,30}, {MT_SPIDER,"SPIDG",25,0,43},
    {MT_WOLFSS,"SSWVG",22,-3,32}
};
int P_MuzzleMask(void){
    int mask=0;
    if(R_VoxelFramePresent)
        for(unsigned i=0;i<sizeof(sockets)/sizeof(*sockets);i++)
            if(R_VoxelFramePresent(sockets[i].frame))mask|=1<<i;
    return mask;
}
int P_MonsterMuzzle(const mobj_t *m,int side,fixed_t *x,fixed_t *y,fixed_t *z){
    if(!m || m->player || netgame || demoplayback || demorecording || arcade_active)return 0;
    for(unsigned i=0;i<sizeof(sockets)/sizeof(*sockets);i++){
        if(m->type!=sockets[i].type)continue;
        if(RunReplay_Playing() ? !(p_runaux&(1<<(RUN_AUX_MUZZLE_SHIFT+i))) :
            (!R_VoxelFramePresent || !R_VoxelFramePresent(sockets[i].frame)))return 0;
        int f=sockets[i].forward,l=sockets[i].left,h=sockets[i].height;
        if(m->type==MT_FATSO && side<0){f=24;l=-35;}
        if(m->type==MT_UNDEAD && side<=0)l=-14;
        if(m->type==MT_HEAD && P_BossSpecialCaco(m)){f=42;h=31;}
        unsigned a=m->angle>>ANGLETOFINESHIFT;
        *x=m->x+f*finecosine[a]-l*finesine[a];
        *y=m->y+f*finesine[a]+l*finecosine[a];
        *z=m->z+h*FRACUNIT;
        return 1;
    }
    return 0;
}

// Use the original target snapshot (including predictive aim), preserving
// each shot's spread relative to that target. No tracking after launch.
int P_MonsterBarrelShot(mobj_t *r,const mobj_t *aim,int side)
{
    mobj_t *boss=r->target;
    if(!boss || !aim || boss->player || side==2 || netgame || demoplayback || demorecording || arcade_active)return 0;
    fixed_t x,y,z;
    if(boss->type==MT_CYBORG && r->type==MT_ROCKET){
        if(RunReplay_Playing() ? !(p_runaux&RUN_AUX_CYBER_BARREL) :
           (!R_VoxelCyber || !R_VoxelCyber()))return 0;
        unsigned facing=boss->angle>>ANGLETOFINESHIFT;
        x=boss->x+46*finecosine[facing]-28*finesine[facing];
        y=boss->y+46*finesine[facing]+28*finecosine[facing];
        z=boss->z+59*FRACUNIT;
    }else if(!P_MonsterMuzzle(boss,side,&x,&y,&z))return 0;
    fixed_t dx=x-boss->x,dy=y-boss->y;
    angle_t spread=r->angle-R_PointToAngle2(boss->x,boss->y,aim->x,aim->y);
    r->angle=R_PointToAngle2(x,y,aim->x,aim->y)+spread;
    unsigned a=r->angle>>ANGLETOFINESHIFT;
    fixed_t speed=r->info->speed;
    r->momx=FixedMul(speed,finecosine[a]);
    r->momy=FixedMul(speed,finesine[a]);
    r->z=z;
    fixed_t range=(fixed_t)hypot((double)aim->x-x,(double)aim->y-y);
    fixed_t targetZ=aim->z+(aim->height<64*FRACUNIT?aim->height/2:32*FRACUNIT);
    r->momz=FixedMul(speed,FixedDiv(targetZ-r->z,range<speed?speed:range));

    // Sweep from the owner to the muzzle, including narrow corners. Never
    // relocate through a wall or skip a player standing against the tube.
    for(int i=1;i<=7;i++){
        if(!P_TryMove(r,boss->x+dx*i/7,boss->y+dy*i/7) || r->z<r->floorz){
            P_ExplodeMissile(r);
            return 0;
        }
    }
    return 1;
}

void P_CheckMissileSpawn (mobj_t* th)
{
    if(R_CyberRocket && th->type==MT_ROCKET)R_CyberRocket(th);
    th->tics -= P_Random()&3;
    if (th->tics < 1)
	th->tics = 1;
    
    // move a little forward so an angle can
    // be computed if it immediately explodes
    th->x += (th->momx>>1);
    th->y += (th->momy>>1);
    th->z += (th->momz>>1);

    if (!P_TryMove (th, th->x, th->y))
	P_ExplodeMissile (th);
}


//
// P_SpawnMissile
//
mobj_t*
P_SpawnMissile
( mobj_t*	source,
  mobj_t*	dest,
  mobjtype_t	type )
{
    return P_SpawnSpreadMissile(source,dest,type,0);
}

mobj_t *P_SpawnSpreadMissile(mobj_t *source,mobj_t *dest,mobjtype_t type,angle_t offset)
{
    return P_SpawnPortMissile(source,dest,type,offset,(int)offset>0?1:-1);
}

mobj_t *P_SpawnPortMissile(mobj_t *source,mobj_t *dest,mobjtype_t type,angle_t offset,int side)
{
    mobj_t*	th;
    angle_t	an;
    int		dist;

    P_PhotoEvent(1,source);
    mobj_t barrageAim;
    if(P_TacticsAim(source,&barrageAim)||P_AggressiveBarrageAim(source,&barrageAim))dest=&barrageAim;
    if (R_MuzzleFlash){
        int saved=p_flashPort;
        p_flashPort=side;
        R_MuzzleFlash(source,wp_plasma,type);
        p_flashPort=saved;
    }

    th = P_SpawnMobj (source->x,
		      source->y,
		      source->z + 4*8*FRACUNIT, type);
    
    if (th->info->seesound)
	S_StartSound (th, th->info->seesound);

    th->target = source;	// where it came from
    an = R_PointToAngle2 (source->x, source->y, dest->x, dest->y) + offset;

    // fuzzy player
    if (dest->flags & MF_SHADOW)
	an += (P_Random()-P_Random())<<20;	

    th->angle = an;
    an >>= ANGLETOFINESHIFT;
    th->momx = FixedMul (th->info->speed, finecosine[an]);
    th->momy = FixedMul (th->info->speed, finesine[an]);
	
    dist = P_AproxDistance (dest->x - source->x, dest->y - source->y);
    dist = dist / th->info->speed;

    if (dist < 1)
	dist = 1;

    th->momz = (dest->z - source->z) / dist;
    P_TacticsFired(source);
    if(p_adaptiveai && P_MortarLaunch(source,th)){
        if(R_CyberRocket)R_CyberRocket(th);
        return th;
    }
    P_AggressiveMissile(th,source);
    P_MonsterBarrelShot(th,dest,side);
    if(th->flags&MF_MISSILE)P_CheckMissileSpawn (th);
	
    return th;
}


//
// P_SpawnPlayerMissile
// Tries to aim at a nearby monster
//
void
P_SpawnPlayerMissile
( mobj_t*	source,
  mobjtype_t	type )
{
    mobj_t*	th;
    angle_t	an;
    
    fixed_t	x;
    fixed_t	y;
    fixed_t	z;
    fixed_t	slope;
    
    // Free look follows the crosshair, even if classic auto-aim sees a
    // monster at a different height. Preserve demo/network trajectories.
    boolean controllerAssist=source->player==&players[consoleplayer]&&controlleractive&&controlleraimassist;
    boolean aimed = source->player && !controllerAssist && (lan_session ? lan_pitch[source->player-players]!=32767 : freeaim && !demoplayback && !demorecording && !netgame);
    fixed_t horizontal = FRACUNIT;
    an = source->angle;
    if (aimed) {
        double pitch = fmax(-1.55, fmin(1.55, lan_session ? lan_pitch[source->player-players]/10000.0 : tourpitch));
        horizontal = (fixed_t)(cos(pitch)*FRACUNIT);
        slope = (fixed_t)(sin(pitch)*FRACUNIT);
    } else {
        slope = P_AimLineAttack(source, an, 16*64*FRACUNIT);
        if (!linetarget) {
            an += 1<<26;
            slope = P_AimLineAttack(source, an, 16*64*FRACUNIT);
            if (!linetarget) { an -= 2<<26; slope = P_AimLineAttack(source, an, 16*64*FRACUNIT); }
            if (!linetarget) { an = source->angle; slope = 0; }
        }
    }
    x = source->x;
    y = source->y;
    z = source->z + 4*8*FRACUNIT/(P_TinyActor(source)?TINY_FACTOR:1);
	
    P_PeekShotOrigin(source,&x,&y,&z);
    th = P_SpawnMobj (x,y,z, type);

    th->target = source; // Sound routing needs the projectile's owner.
    Arcade_TrackProjectile(th);HL_Link(th);
    if (th->info->seesound)
	S_StartSound (th, th->info->seesound);

    th->angle = an;
    th->momx = FixedMul( FixedMul(th->info->speed,horizontal),
			 finecosine[an>>ANGLETOFINESHIFT]);
    th->momy = FixedMul( FixedMul(th->info->speed,horizontal),
			 finesine[an>>ANGLETOFINESHIFT]);
    th->momz = FixedMul( th->info->speed, slope);

    P_CheckMissileSpawn (th);
}


/* Session-local rewind state; existing disk save formats stay unchanged. */
#include "p_rewind.h"
void P_MobjRewindState(void) {
 REWIND_STATE(attackrange);
 REWIND_STATE(replayActorIds);REWIND_STATE(replayActorSerial);REWIND_STATE(replayActorNext);
 REWIND_STATE(itemrespawnque);REWIND_STATE(itemrespawntime);REWIND_STATE(iquehead);REWIND_STATE(iquetail);
}
