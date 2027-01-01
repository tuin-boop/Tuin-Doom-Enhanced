#include "run_highlights.h"
#include "p_deathpack.h"
#include "p_bosshealth.h"
#include "p_arena.h"
#include "m_arcade.h"
#include "p_notices.h"
#include "g_mapinfo.h"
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
// DESCRIPTION:  none
//
//-----------------------------------------------------------------------------


static const char
rcsid[] = "$Id: g_game.c,v 1.8 1997/02/03 22:45:09 b1 Exp $";

#include <string.h>
#include <stdlib.h>
#include <math.h>

#include "doomdef.h"
#include "i_lan.h"
#include "doomstat.h"
#include "p_rewind.h"
#include "p_run_replay.h"

#include "z_zone.h"
#include "f_finale.h"
#include "m_argv.h"
#include "m_misc.h"
#include "m_menu.h"
#include "m_random.h"
#include "i_system.h"

#include "p_setup.h"
#include "p_saveg.h"
#include "p_tick.h"

#include "d_main.h"

#include "wi_stuff.h"
#include "hu_stuff.h"
#include "st_stuff.h"
#include "am_map.h"

// Needs access to LFB.
#include "v_video.h"

#include "w_wad.h"
#include "doomdata.h"
#include <limits.h>

#include "p_local.h"
#include "p_solid.h"
#include "p_kamehameha.h"
#include "p_digwall.h"

#include "s_sound.h"

// Data.
#include "dstrings.h"
#include "sounds.h"

// SKY handling - still the wrong place.
#include "r_data.h"
#include "r_sky.h"
#include "r_main.h"



#include "g_game.h"
#include "d_deh.h"


#define SAVESTRINGSIZE	24



boolean	G_CheckDemoStatus (void);
void	G_ReadDemoTiccmd (ticcmd_t* cmd);
void	G_WriteDemoTiccmd (ticcmd_t* cmd);
void	G_PlayerReborn (int player);
void	G_InitNew (skill_t skill, int episode, int map);

void	G_DoReborn (int playernum);

void	G_DoLoadLevel (void);
void	G_DoNewGame (void);
void	G_DoLoadGame (void);
void	G_DoPlayDemo (void);
void	G_DoCompleted (void);
void	G_DoVictory (void);
void	G_DoWorldDone (void);
void	G_DoSaveGame (void);


gameaction_t    gameaction;
gamestate_t     gamestate;
skill_t         gameskill;
boolean		respawnmonsters;
int             gameepisode;
int             gamemap;

boolean         paused;
boolean         controlleractive;
boolean         controlleraimassist = true;
static int      controllermovex, controllermovey, controllerturnx;
extern void I_Render3DControllerAimPitch(float pitch, int active);
static boolean controllergesture,controlleraltgesture;
void G_SetControllerAltGesture(boolean down){controlleraltgesture=down;}
void G_SetControllerGesture(boolean down){controllergesture=down;}
void G_SetControllerActive (boolean active) { controlleractive = active;if(!active){controllergesture=false;controlleraltgesture=false;} }
void G_SetControllerAxes (int moveX, int moveY, int turnX)
{
    controllermovex = moveX < -127 ? -127 : moveX > 127 ? 127 : moveX;
    controllermovey = moveY < -127 ? -127 : moveY > 127 ? 127 : moveY;
    controllerturnx = turnX < -254 ? -254 : turnX > 254 ? 254 : turnX;
}

/* While firing with a controller, gently steer toward the nearest visible
 * monster in front of the player, including its vertical position. */
static int ControllerAimCorrection (mobj_t *player)
{
    thinker_t *thinker;
    mobj_t *target, *closest = NULL;
    fixed_t distance, closestDistance = 1024 * FRACUNIT;
    int32_t bestDelta = 0;
    const int32_t aimArc = (int32_t)0x18e38e38; /* 35 degrees */
    const int maxTurn = 910; /* 5 degrees per tic */

    if (!player || !(player->flags & MF_SHOOTABLE))
    {
        I_Render3DControllerAimPitch(0, 0);
        return 0;
    }

    for (thinker = thinkercap.next; thinker != &thinkercap; thinker = thinker->next)
    {
        if (thinker->function.acp1 != (actionf_p1)P_MobjThinker)
            continue;
        target = (mobj_t *)thinker;
        if (target == player || target->player || target->health <= 0 ||
            !(target->flags & MF_COUNTKILL))
            continue;
        distance = P_AproxDistance(target->x - player->x, target->y - player->y);
        if (distance >= closestDistance)
            continue;
        int32_t delta = (int32_t)(R_PointToAngle2(player->x, player->y,
                                                  target->x, target->y) - player->angle);
        if (delta > aimArc || delta < -aimArc)
            continue;
        /* Sight checks walk map geometry. Reject distant and off-axis monsters
         * first so auto-aim stays cheap in crowded maps such as Chillax. */
        if (!P_CheckSight(player, target))
            continue;
        closestDistance = distance;
        bestDelta = delta;
        closest = target;
    }

    if (!closest)
    {
        I_Render3DControllerAimPitch(0, 0);
        return 0;
    }
    {
        float horizontal = (float)closestDistance / FRACUNIT;
        float vertical = (float)(closest->z + closest->height / 2 - player->player->viewz) / FRACUNIT;
        I_Render3DControllerAimPitch(atan2f(vertical, horizontal), 1);
    }
    int correction = bestDelta / 65536;
    if (correction > maxTurn) correction = maxTurn;
    if (correction < -maxTurn) correction = -maxTurn;
    return correction;
}
boolean         sendpause;             	// send a pause event next tic
boolean         sendsave;             	// send a save event next tic
boolean         usergame;               // ok to save / end game

boolean         timingdemo;             // if true, exit with report on completion
boolean         nodrawers;              // for comparative timing purposes
boolean         noblit;                 // for comparative timing purposes
int             starttime;          	// for comparative timing purposes

boolean         viewactive;

boolean         deathmatch;           	// only if started as net death
int g_localrespawn;
boolean         netgame;                // only true if packets are broadcast
boolean         playeringame[MAXPLAYERS];
int p_runaux=0;
int r_spraytool=0; /* Local cosmetic tool: never emits weapon attacks. */
player_t        players[MAXPLAYERS];

int             consoleplayer;          // player taking events and displaying
int             displayplayer;          // view being displayed
int             gametic;
int             levelstarttic;          // gametic at level start
int             totalkills, totalitems, totalsecret;    // for intermission

char            demoname[32];
int director_demo=0;
static int director_record_pending=0;
static char director_take[28];
extern float I_DirectorPitch(void);
extern void I_DirectorSetPitch(float);
extern void Director_DemoEnded(int);
extern void Director_LevelExit(void);
void G_DirectorRecord(const char *name){
    snprintf(director_take,sizeof(director_take),"%s",name);
    director_record_pending=1;G_DeferedInitNew(gameskill,gameepisode,gamemap);
}
void G_DirectorPlay(const char *name){
    snprintf(director_take,sizeof(director_take),"%s",name);
    director_demo=1;G_DeferedPlayDemo(director_take);
}

boolean         demorecording;
boolean         demoplayback;
boolean		netdemo;
byte*		demobuffer;
byte*		demo_p;
byte*		demoend;
boolean         singledemo;            	// quit after playing a demo from cmdline

boolean         precache = true;        // if true, load all graphics at start

wbstartstruct_t wminfo;               	// parms for world map / intermission

short		consistancy[MAXPLAYERS][BACKUPTICS];

byte*		savebuffer;


//
// controls (have defaults)
//
int key_flashlight='f',key_bullettime='x',key_rewind='z',key_gesture='r';
int key_wheel='q',key_pda='p',key_map=KEY_TAB,key_pause=KEY_PAUSE,key_use_alt='e';
int key_nextweapon,key_prevweapon,key_hud='h';
int key_weapon[8]={'1','2','3','4','5','6','7','8'};
int G_WeaponKey(int key){for(int i=0;i<8;++i)if(key&&key==key_weapon[i])return i;return -1;}
int             key_right;
int		key_left;

int		key_up;
int		key_down;
int             key_strafeleft;
int		key_straferight;
int             key_fire;
int		key_use;
int		key_strafe;
int		key_speed;

int             mousebfire;
int             mousebstrafe;
int             mousebforward;

int             joybfire;
int             joybstrafe;
int             joybuse;
int             joybspeed;



#define MAXPLMOVE		(forwardmove[1])

#define TURBOTHRESHOLD	0x32

fixed_t		forwardmove[2] = {0x19, 0x32};
fixed_t		sidemove[2] = {0x18, 0x28};
fixed_t		angleturn[3] = {640, 1280, 320};	// + slow turn

#define SLOWTURNTICS	6

#define NUMKEYS		256

boolean         gamekeydown[NUMKEYS];
int             turnheld;				// for accelerative turning

boolean		mousearray[4];
static boolean tallyClick;
boolean*	mousebuttons = &mousearray[1];		// allow [-1]

// mouse values are used once
int             mousex;
int		mousey;

int             dclicktime;
int		dclickstate;
int		dclicks;
int             dclicktime2;
int		dclickstate2;
int		dclicks2;

// joystick values are repeated
int             joyxmove;
int		joyymove;
boolean         joyarray[5];
boolean*	joybuttons = &joyarray[1];		// allow [-1]

int		savegameslot;
char		savedescription[32];


#define	BODYQUESIZE	32

mobj_t*		bodyque[BODYQUESIZE];
int		bodyqueslot;

void*		statcopy;				// for statistics driver



int G_CmdChecksum (ticcmd_t* cmd)
{
    int		i;
    int		sum = 0;

    for (i=0 ; i< sizeof(*cmd)/4 - 1 ; i++)
	sum += ((int *)cmd)[i];

    return sum;
}


//
// G_BuildTiccmd
// Builds a ticcmd from all of the available inputs
// or reads it from the demo buffer.
// If recording a demo, write it out
//
void G_BuildTiccmd (ticcmd_t* cmd)
{
    int		i;
    boolean	strafe;
    boolean	bstrafe;
    int		speed;
    int		tspeed;
    int		forward;
    int		side;

    ticcmd_t*	base;

    base = I_BaseTiccmd ();		// empty, or external driver
    memcpy (cmd,base,sizeof(*cmd));

    cmd->consistancy =
	consistancy[consoleplayer][maketic%BACKUPTICS];


    int kameTool=players[consoleplayer].readyweapon==wp_bfg&&P_KamehamehaEnabled(&players[consoleplayer]);
    int flashlightTool=R_RunReplayLight&&R_RunReplayLight()==1&&!netgame&&!demoplayback&&!demorecording;
    p_runaux=(!r_spraytool&&!flashlightTool&&!menuactive&&!paused&&(mousebuttons[1]||controlleraltgesture)&&!kameTool&&!(players[consoleplayer].readyweapon==wp_missile&&(players[consoleplayer].cheats&CF_ROMERO))?1:0)
        |(!r_spraytool&&!flashlightTool&&!menuactive&&!paused&&(gamekeydown[key_gesture]||controllergesture)?2:0)
        |(!menuactive&&!paused&&(gamekeydown[key_use]||(P_UseUZMovement()&&key_use_alt&&gamekeydown[key_use_alt])||joybuttons[joybuse])?4:0);
    if(flashlightTool)p_runaux|=RUN_AUX_FLASHLIGHT_TOOL;
    if(R_WeaponAux&&!RunReplay_Playing())R_WeaponAux(p_runaux&1,p_runaux&2,p_runaux&4);
    strafe = gamekeydown[key_strafe] || ((!R_WeaponAux||mousebstrafe!=1)&&mousebuttons[mousebstrafe])
	|| joybuttons[joybstrafe];
    speed = gamekeydown[key_speed] || joybuttons[joybspeed];
    if(P_UseUZMovement())speed=!speed; /* cl_run=true; Shift walks. */

    forward = side = 0;

    // use two stage accelerative turning
    // on the keyboard and joystick
    if (joyxmove < 0
	|| joyxmove > 0
	|| gamekeydown[key_right]
	|| gamekeydown[key_left])
	turnheld += ticdup;
    else
	turnheld = 0;

    if (turnheld < SLOWTURNTICS)
	tspeed = 2;             // slow turn
    else
	tspeed = speed;

    // let movement keys cancel each other out
    if (strafe)
    {
	if (gamekeydown[key_right])
	{
	    // fprintf(stderr, "strafe right\n");
	    side += sidemove[speed];
	}
	if (gamekeydown[key_left])
	{
	    //	fprintf(stderr, "strafe left\n");
	    side -= sidemove[speed];
	}
	if (joyxmove)
	    side += sidemove[speed] * joyxmove / 127;

    }
    else
    {
	if (gamekeydown[key_right])
	    cmd->angleturn -= angleturn[tspeed];
	if (gamekeydown[key_left])
	    cmd->angleturn += angleturn[tspeed];
	if (joyxmove)
	    cmd->angleturn -= angleturn[tspeed] * joyxmove / 127;
    }

    if (gamekeydown[key_up])
    {
	// fprintf(stderr, "up\n");
	forward += forwardmove[speed];
    }
    if (gamekeydown[key_down])
    {
	// fprintf(stderr, "down\n");
	forward -= forwardmove[speed];
    }
    if (joyymove)
	forward -= forwardmove[speed] * joyymove / 127;
    /* Keep controller inputs independent from mouse strafe/turn state so
     * keyboard, mouse and controller can be mixed freely. */
    if (controllermovex)
	side += sidemove[speed] * controllermovex / 127;
    if (controllermovey)
	forward -= forwardmove[speed] * controllermovey / 127;
    if (controllerturnx)
	cmd->angleturn -= angleturn[tspeed] * controllerturnx * 5 / (127 * 4);
    if (!r_spraytool&&!flashlightTool && controlleractive && controlleraimassist && joybuttons[0] &&
        gamestate == GS_LEVEL && !menuactive && !paused &&
        players[consoleplayer].mo)
        cmd->angleturn += ControllerAimCorrection(players[consoleplayer].mo);
    else
        I_Render3DControllerAimPitch(0, 0);
    if (gamekeydown[key_straferight])
	side += sidemove[speed];
    if (gamekeydown[key_strafeleft])
	side -= sidemove[speed];

    // Cheat alternate fire uses an otherwise unused command bit (single player only).
    if(!r_spraytool&&!flashlightTool&&!menuactive&&!paused&&!netgame&&!demoplayback&&!demorecording&&mousebuttons[1]
       &&(kameTool||(players[consoleplayer].readyweapon==wp_missile&&(players[consoleplayer].cheats&CF_ROMERO))))
        cmd->buttons|=BT_ATTACK|BT_ROMERO_ALT;
    // buttons
    cmd->chatchar = HU_dequeueChatChar();

    if (!r_spraytool&&!flashlightTool && (gamekeydown[key_fire] || mousebuttons[mousebfire]
	|| joybuttons[joybfire]))
	cmd->buttons |= BT_ATTACK;

    if ((gamekeydown[key_use]||(P_UseUZMovement()&&key_use_alt&&gamekeydown[key_use_alt])) || joybuttons[joybuse] )
    {
	cmd->buttons |= BT_USE;
	// clear double clicks if hit use button
	dclicks = 0;
    }

    // Physical left click confirms independently of weapon/tool bindings.
    if (gamestate==GS_INTERMISSION && !menuactive && !paused && (tallyClick || mousebuttons[0]))
        cmd->buttons |= BT_ATTACK;
    tallyClick=false;

    // chainsaw overrides
    for (i=0 ; i<NUMWEAPONS-1 ; i++)
	if (key_weapon[i]&&gamekeydown[key_weapon[i]])
	{
            if(flashlightTool&&R_FlashlightPutAway&&!RunReplay_Playing()) {
                R_FlashlightPutAway();flashlightTool=0;
                p_runaux&=~RUN_AUX_FLASHLIGHT_TOOL;
            }
	    cmd->buttons |= BT_CHANGE;
	    cmd->buttons |= i<<BT_WEAPONSHIFT;
	    break;
	}

    // mouse
    if (mousebuttons[mousebforward])
	forward += forwardmove[speed];

    // forward double click
    if (mousebuttons[mousebforward] != dclickstate && dclicktime > 1 )
    {
	dclickstate = mousebuttons[mousebforward];
	if (dclickstate)
	    dclicks++;
	if (dclicks == 2)
	{
	    cmd->buttons |= BT_USE;
	    dclicks = 0;
	}
	else
	    dclicktime = 0;
    }
    else
    {
	dclicktime += ticdup;
	if (dclicktime > 20)
	{
	    dclicks = 0;
	    dclickstate = 0;
	}
    }

    // strafe double click
    bstrafe =
	((!R_WeaponAux||mousebstrafe!=1)&&mousebuttons[mousebstrafe])
	|| joybuttons[joybstrafe];
    if (bstrafe != dclickstate2 && dclicktime2 > 1 )
    {
	dclickstate2 = bstrafe;
	if (dclickstate2)
	    dclicks2++;
	if (dclicks2 == 2)
	{
	    cmd->buttons |= BT_USE;
	    dclicks2 = 0;
	}
	else
	    dclicktime2 = 0;
    }
    else
    {
	dclicktime2 += ticdup;
	if (dclicktime2 > 20)
	{
	    dclicks2 = 0;
	    dclickstate2 = 0;
	}
    }

    forward += mousey;
    // A tic's summed motion must fit angleturn (a short) or a flick turns backwards.
    if (mousex > 4095) mousex = 4095;
    else if (mousex < -4095) mousex = -4095;
    if (strafe)
	side += mousex*2;
    else
	cmd->angleturn -= mousex*0x8;

    mousex = mousey = 0;

    if (forward > MAXPLMOVE)
	forward = MAXPLMOVE;
    else if (forward < -MAXPLMOVE)
	forward = -MAXPLMOVE;
    if (side > MAXPLMOVE)
	side = MAXPLMOVE;
    else if (side < -MAXPLMOVE)
	side = -MAXPLMOVE;

    cmd->forwardmove += forward;
    cmd->sidemove += side;

    // special buttons
    if (sendpause)
    {
	sendpause = false;
	cmd->buttons = BT_SPECIAL | BTS_PAUSE;
    }

    if (sendsave)
    {
	sendsave = false;
	cmd->buttons = BT_SPECIAL | BTS_SAVEGAME | (savegameslot<<BTS_SAVESHIFT);
    }
}


//
// G_DoLoadLevel
//
extern  gamestate_t     wipegamestate;

void G_DoLoadLevel (void)
{
    int             i;

    // Set the sky map.
    // First thing, we have a dummy sky texture name,
    //  a flat. The data is in the WAD only because
    //  we look for an actual index, instead of simply
    //  setting one.
    skyflatnum = R_FlatNumForName ( SKYFLATNAME );

    // DOOM determines the sky texture to be used
    // depending on the current episode, and the game version.
    if (gamemode == commercial)
    {
	skytexture = R_TextureNumForName ("SKY3");
	if (gamemap < 12)
	    skytexture = R_TextureNumForName ("SKY1");
	else
	    if (gamemap < 21)
		skytexture = R_TextureNumForName ("SKY2");
    }

    levelstarttic = gametic;        // for time calculation

    if (wipegamestate == GS_LEVEL)
	wipegamestate = -1;             // force a wipe

    gamestate = GS_LEVEL;

    for (i=0 ; i<MAXPLAYERS ; i++)
    {
	if (playeringame[i] && players[i].playerstate == PST_DEAD)
	    players[i].playerstate = PST_REBORN;
	memset (players[i].frags,0,sizeof(players[i].frags));
    }

    {
        const mapinfo_t *info=G_MapInfo(gameepisode,gamemap);
        if(info&&info->sky[0]&&R_CheckTextureNumForName((char*)info->sky)>=0)
            skytexture=R_TextureNumForName((char*)info->sky);
    }
    P_SetupLevel (gameepisode, gamemap, 0, gameskill);
    HL_Reset(0);
    P_NoticeLevel();
    displayplayer = consoleplayer;		// view the guy you are playing
    starttime = I_GetTime ();
    gameaction = ga_nothing;
    Z_CheckHeap ();

    // clear cmd building stuff
    memset (gamekeydown, 0, sizeof(gamekeydown));
    joyxmove = joyymove = 0;
    mousex = mousey = 0;
    sendpause = sendsave = paused = false;
    tallyClick=false;
    memset (mousearray, 0, sizeof(mousearray));
    memset (joyarray, 0, sizeof(joyarray));
}


//
// G_Responder
// Get info needed to make ticcmd_ts for the players.
//
boolean G_Responder (event_t* ev)
{
    // allow spy mode changes even during the demo
    if (gamestate == GS_LEVEL && ev->type == ev_keydown
	&& ev->data1 == KEY_F12 && (singledemo || !deathmatch) )
    {
	// spy mode
	do
	{
	    displayplayer++;
	    if (displayplayer == MAXPLAYERS)
		displayplayer = 0;
	} while (!playeringame[displayplayer] && displayplayer != consoleplayer);
	return true;
    }

    // any other key pops up menu if in demos
    if (gameaction == ga_nothing && !singledemo &&
	(demoplayback || gamestate == GS_DEMOSCREEN)
	)
    {
	if (ev->type == ev_keydown ||
	    (ev->type == ev_mouse && ev->data1) ||
	    (ev->type == ev_joystick && ev->data1) )
	{
	    M_StartControlPanel ();
	    return true;
	}
	return false;
    }

    if (gamestate == GS_LEVEL)
    {
#if 0
	if (devparm && ev->type == ev_keydown && ev->data1 == ';')
	{
	    G_DeathMatchSpawnPlayer (0);
	    return true;
	}
#endif
	if (HU_Responder (ev))
	    return true;	// chat ate the event
	if (ST_Responder (ev))
	    return true;	// status window ate it
	if (AM_Responder (ev))
	    return true;	// automap ate it
    }

    if (gamestate == GS_FINALE)
    {
	if (F_Responder (ev))
	    return true;	// finale ate the event
    }

    switch (ev->type)
    {
      case ev_keydown:
	if (key_pause && ev->data1 == key_pause)
	{
	    sendpause = true;
	    return true;
	}
	if (ev->data1 <NUMKEYS)
	    gamekeydown[ev->data1] = true;
	return true;    // eat key down events

      case ev_keyup:
	if (ev->data1 <NUMKEYS)
	    gamekeydown[ev->data1] = false;
	return false;   // always let key up events filter down

      case ev_mouse:
        // Keep a short press even if SDL delivers both edges in one tic.
        if (gamestate==GS_INTERMISSION && !menuactive && !paused &&
            (ev->data1&1) && !mousebuttons[0])
            tallyClick=true;
	mousebuttons[0] = ev->data1 & 1;
	mousebuttons[1] = ev->data1 & 2;
	mousebuttons[2] = ev->data1 & 4;
	// Uncapped frames post one mouse event each, several per tic:
	// sum them until G_BuildTiccmd uses and clears the motion.
	mousex += ev->data2*(mouseSensitivity+5)/10;
	mousey += ev->data3*(mouseSensitivity+5)/10;
	return true;    // eat events

      case ev_joystick:
	joybuttons[0] = ev->data1 & 1;
	joybuttons[1] = ev->data1 & 2;
	joybuttons[2] = ev->data1 & 4;
	joybuttons[3] = ev->data1 & 8;
	joyxmove = ev->data2;
	joyymove = ev->data3;
	return true;    // eat events

      default:
	break;
    }

    return false;
}



//
// G_Ticker
// Make ticcmd_ts for the players.
//
void G_Ticker (void)
{
    int		i;
    int		buf;
    ticcmd_t*	cmd;

    if(RunReplay_Service())return;
    int hlWasDead=players[consoleplayer].health<=0;
    if(P_RewindTicker()){HL_Rewind(hlWasDead);return;}

    // do player reborns if needed
    for (i=0 ; i<MAXPLAYERS ; i++)
	if (playeringame[i] && players[i].playerstate == PST_REBORN)
	    G_DoReborn (i);

    // do things to change the game state
    while (gameaction != ga_nothing)
    {
	switch (gameaction)
	{
	  case ga_loadlevel:
	    G_DoLoadLevel ();
	    break;
	  case ga_newgame:
	    G_DoNewGame ();
	    break;
	  case ga_loadgame:
	    G_DoLoadGame ();
	    break;
	  case ga_savegame:
	    G_DoSaveGame ();
	    break;
	  case ga_playdemo:
	    G_DoPlayDemo ();
	    break;
	  case ga_completed:
	    G_DoCompleted ();
	    break;
	  case ga_victory:
	    F_StartFinale ();
	    break;
	  case ga_worlddone:
	    G_DoWorldDone ();
	    break;
	  case ga_screenshot:
	    M_ScreenShot ();
	    gameaction = ga_nothing;
	    break;
	  case ga_nothing:
	    break;
	}
    }

    if(director_demo&&menuactive)return;
    // get commands, check consistancy,
    // and build new consistancy check
    buf = (gametic/ticdup)%BACKUPTICS;

    for (i=0 ; i<MAXPLAYERS ; i++)
    {
	if (playeringame[i])
	{
	    cmd = &players[i].cmd;

	    memcpy (cmd, &netcmds[i][buf], sizeof(ticcmd_t));

	    if (demoplayback)
		G_ReadDemoTiccmd (cmd);
	    if (demorecording)
		G_WriteDemoTiccmd (cmd);

	    // check for turbo cheats
	    if (cmd->forwardmove > TURBOTHRESHOLD
		&& !(gametic&31) && ((gametic>>5)&3) == i )
	    {
		static char turbomessage[80];
		extern char *player_names[4];
		sprintf (turbomessage, "%s is turbo!",player_names[i]);
		players[consoleplayer].message = turbomessage;
	    }

	    if (netgame && !lan_session && !netdemo && !(gametic%ticdup) )
	    {
		if (gametic > BACKUPTICS
		    && consistancy[i][buf] != cmd->consistancy)
		{
		    I_Error ("consistency failure (%i should be %i)",
			     cmd->consistancy, consistancy[i][buf]);
		}
		if (players[i].mo)
		    consistancy[i][buf] = players[i].mo->x;
		else
		    consistancy[i][buf] = rndindex;
	    }
	}
    }

    // check for special buttons
    for (i=0 ; i<MAXPLAYERS ; i++)
    {
	if (playeringame[i])
	{
	    if (players[i].cmd.buttons & BT_SPECIAL)
	    {
		switch (players[i].cmd.buttons & BT_SPECIALMASK)
		{
		  case BTS_PAUSE:
		    paused ^= 1;
		    if (paused)
			S_PauseSound ();
		    else
			S_ResumeSound ();
		    break;

		  case BTS_SAVEGAME:
		    if (!savedescription[0])
			strcpy (savedescription, "NET GAME");
		    savegameslot =
			(players[i].cmd.buttons & BTS_SAVEMASK)>>BTS_SAVESHIFT;
		    gameaction = ga_savegame;
		    break;
		}
	    }
	}
    }

    // do main actions
    switch (gamestate)
    {
      case GS_LEVEL:
        {int previousLevelTime,substeps=0;
        do {
            if(!RunReplay_BeforeTick())break;
            previousLevelTime=leveltime;
            P_Ticker();if(leveltime!=previousLevelTime)HL_Tick();ST_Ticker();AM_Ticker();HU_Ticker();
            RunReplay_AfterTick();P_RewindCapture();
        }while(++substeps<20&&RunReplay_AdvanceMore(previousLevelTime));
        }
	break;

      case GS_INTERMISSION:
	WI_Ticker ();
	break;

      case GS_FINALE:
	F_Ticker ();
	break;

      case GS_DEMOSCREEN:
	D_PageTicker ();
	break;
    }
}


//
// PLAYER STRUCTURE FUNCTIONS
// also see P_SpawnPlayer in P_Things
//

//
// G_InitPlayer
// Called at the start.
// Called by the game initialization functions.
//
void G_InitPlayer (int player)
{
    player_t*	p;

    // set up the saved info
    p = &players[player];

    // clear everything else to defaults
    G_PlayerReborn (player);

}



//
// G_PlayerFinishLevel
// Can when a player completes a level.
//
void G_PlayerFinishLevel (int player)
{
    player_t*	p;

    p = &players[player];

    memset (p->powers, 0, sizeof (p->powers));
    memset (p->cards, 0, sizeof (p->cards));
    p->mo->flags &= ~MF_SHADOW;		// cancel invisibility
    p->extralight = 0;			// cancel gun flashes
    p->fixedcolormap = 0;		// cancel ir gogles
    p->damagecount = 0;			// no palette changes
    p->bonuscount = 0;
}


//
// G_PlayerReborn
// Called after a player dies
// almost everything is cleared and initialized
//
void G_PlayerReborn (int player)
{
    player_t*	p;
    int		i;
    int		frags[MAXPLAYERS];
    int		killcount;
    int		itemcount;
    int		secretcount;

    memcpy (frags,players[player].frags,sizeof(frags));
    killcount = players[player].killcount;
    itemcount = players[player].itemcount;
    secretcount = players[player].secretcount;

    p = &players[player];
    memset (p, 0, sizeof(*p));

    memcpy (players[player].frags, frags, sizeof(players[player].frags));
    players[player].killcount = killcount;
    players[player].itemcount = itemcount;
    players[player].secretcount = secretcount;

    p->usedown = p->attackdown = true;	// don't do anything immediately
    p->playerstate = PST_LIVE;
    p->health = deh_initial_health;
    p->readyweapon = p->pendingweapon = wp_pistol;
    p->weaponowned[wp_fist] = true;
    p->weaponowned[wp_pistol] = true;
    p->ammo[am_clip] = deh_initial_bullets;

    for (i=0 ; i<NUMAMMO ; i++)
	p->maxammo[i] = maxammo[i];

}

//
// G_CheckSpot
// Returns false if the player cannot be respawned
// at the given mapthing_t spot
// because something is occupying it
//
void P_SpawnPlayer (mapthing_t* mthing);

boolean
G_CheckSpot
( int		playernum,
  mapthing_t*	mthing )
{
    fixed_t		x;
    fixed_t		y;
    subsector_t*	ss;
    unsigned		an;
    mobj_t*		mo;
    int			i;

    if (!players[playernum].mo)
    {
	// first spawn of level, before corpses
	for (i=0 ; i<playernum ; i++)
	    if (players[i].mo->x == mthing->x << FRACBITS
		&& players[i].mo->y == mthing->y << FRACBITS)
		return false;
	return true;
    }

    x = mthing->x << FRACBITS;
    y = mthing->y << FRACBITS;

    if (!P_CheckPosition (players[playernum].mo, x, y) )
	return false;

    // flush an old corpse if needed
    if (bodyqueslot >= BODYQUESIZE)
	P_RemoveMobj (bodyque[bodyqueslot%BODYQUESIZE]);
    bodyque[bodyqueslot%BODYQUESIZE] = players[playernum].mo;
    bodyqueslot++;

    // spawn a teleport fog
    ss = R_PointInSubsector (x,y);
    // Wrap in unsigned BAM before shifting. At 180 degrees a signed
    // shift would sign-extend the angle into an invalid fine table index.
    an = ((angle_t)ANG45 * (mthing->angle / 45)) >> ANGLETOFINESHIFT;

    mo = P_SpawnMobj (x+20*finecosine[an], y+20*finesine[an]
		      , ss->sector->floorheight
		      , MT_TFOG);

    if (players[consoleplayer].viewz != 1)
	S_StartSound (mo, sfx_telept);	// don't start sound on first frame

    return true;
}


//
// G_DeathMatchSpawnPlayer
// Spawns a player at one of the random death match spots
// called at level load and each death
//
void G_DeathMatchSpawnPlayer (int playernum)
{
    int             i,j;
    int				selections;

    selections = deathmatch_p - deathmatchstarts;
    if (selections < 4)
	I_Error ("Only %i deathmatch spots, 4 required", selections);

    for (j=0 ; j<20 ; j++)
    {
	i = P_Random() % selections;
	if (G_CheckSpot (playernum, &deathmatchstarts[i]) )
	{
	    deathmatchstarts[i].type = playernum+1;
	    P_SpawnPlayer (&deathmatchstarts[i]);
	    return;
	}
    }

    // no good spot, so the player will probably get stuck
    P_SpawnPlayer (&playerstarts[playernum]);
}

//
// G_DoReborn
//
void G_DoReborn (int playernum)
{
    int                             i;

    if(!netgame&&g_localrespawn&&!demoplayback&&!demorecording&&!arcade_active)
    {
        // Preserve the live world. Keys must survive because local key pickups
        // are consumed, unlike real cooperative multiplayer pickups.
        boolean cards[NUMCARDS];
        int clear;
        memcpy(cards,players[playernum].cards,sizeof(cards));
        players[playernum].mo->player=NULL;
        clear=G_CheckSpot(playernum,&playerstarts[playernum]);
        P_SpawnPlayer(&playerstarts[playernum]);
        // A monster camping the start must not trap a newly spawned player.
        if(!clear)P_TeleportMove(players[playernum].mo,players[playernum].mo->x,players[playernum].mo->y);
        memcpy(players[playernum].cards,cards,sizeof(cards));
        return;
    }


    if (!netgame)
    {
	// reload the level from scratch
	gameaction = ga_loadlevel;
    }
    else
    {
	// respawn at the start

	// first dissasociate the corpse
	players[playernum].mo->player = NULL;

	// spawn at random spot if in death match
	if (deathmatch)
	{
	    G_DeathMatchSpawnPlayer (playernum);
	    return;
	}

	if (G_CheckSpot (playernum, &playerstarts[playernum]) )
	{
	    P_SpawnPlayer (&playerstarts[playernum]);
	    return;
	}

	// try to spawn at one of the other players spots
	for (i=0 ; i<MAXPLAYERS ; i++)
	{
	    if (G_CheckSpot (playernum, &playerstarts[i]) )
	    {
		playerstarts[i].type = playernum+1;	// fake as other player
		P_SpawnPlayer (&playerstarts[i]);
		playerstarts[i].type = i+1;		// restore
		return;
	    }
	    // he's going to be inside something.  Too bad.
	}
	P_SpawnPlayer (&playerstarts[playernum]);
    }
}


void G_ScreenShot (void)
{
    gameaction = ga_screenshot;
}



// DOOM Par Times
int pars[4][10] =
{
    {0},
    {0,30,75,120,90,165,180,180,30,165},
    {0,90,90,90,120,90,360,240,30,170},
    {0,90,45,90,150,90,90,165,30,135}
};

// DOOM II Par Times
int cpars[32] =
{
    30,90,120,120,90,150,120,120,270,90,	//  1-10
    210,150,150,150,210,150,420,150,210,150,	// 11-20
    240,150,180,150,150,300,330,420,300,180,	// 21-30
    120,30					// 31-32
};


//
// G_DoCompleted
//
boolean		secretexit;
extern char*	pagename;

void G_ExitLevel (void)
{
    secretexit = false;
    P_NoticeExit(0);
    gameaction = ga_completed;
}

// Here's for the german edition.
void G_SecretExitLevel (void)
{
    // IF NO WOLF3D LEVELS, NO SECRET EXIT!
    if ( (gamemode == commercial)
      && (W_CheckNumForName("map31")<0))
	secretexit = false;
    else
	secretexit = true;
    P_NoticeExit(secretexit);
    gameaction = ga_completed;
}

void G_DoCompleted (void)
{
    if(director_demo){G_CheckDemoStatus();Director_LevelExit();return;}
    if(Arcade_Finish(1))return;
    int             i;

    gameaction = ga_nothing;

    for (i=0 ; i<MAXPLAYERS ; i++)
	if (playeringame[i])
	    G_PlayerFinishLevel (i);        // take away cards and stuff

    if (automapactive)
	AM_Stop ();

    if (gamemode != commercial && gamemap == 9)
        for (i=0 ; i<MAXPLAYERS ; i++)
            players[i].didsecret = true;

    // Keep the immediate episode ending for games without a solo recap.
    if (gamemode != commercial && gamemap == 8 && !HL_CanShow()) {
        gameaction = ga_victory;
        return;
    }

    wminfo.didsecret = players[consoleplayer].didsecret;
    wminfo.epsd = gameepisode -1;
    wminfo.last = gamemap -1;

    // wminfo.next is 0 biased, unlike gamemap
    if ( gamemode == commercial)
    {
	if (secretexit)
	    switch(gamemap)
	    {
	      case 15: wminfo.next = 30; break;
	      case 31: wminfo.next = 31; break;
	    }
	else
	    switch(gamemap)
	    {
	      case 31:
	      case 32: wminfo.next = 15; break;
	      default: wminfo.next = gamemap;
	    }
    }
    else
    {
	if (secretexit)
	    wminfo.next = 8; 	// go to secret level
	else if (gamemap == 9)
	{
	    // returning from secret level
	    switch (gameepisode)
	    {
	      case 1:
		wminfo.next = 3;
		break;
	      case 2:
		wminfo.next = 5;
		break;
	      case 3:
		wminfo.next = 6;
		break;
	      case 4:
		wminfo.next = 2;
		break;
	    }
	}
	else
	    wminfo.next = gamemap;          // go to next level
    }

    {
        const mapinfo_t *info=G_MapInfo(gameepisode,gamemap);
        if(info){const char *next=secretexit?info->secret:info->next;int ep=0,map=0;
            if(gamemode!=commercial&&sscanf(next,"E%dM%d",&ep,&map)==2&&ep==gameepisode&&map>=1&&map<=9)wminfo.next=map-1;
        }
    }
    wminfo.maxkills = totalkills;
    wminfo.maxitems = totalitems;
    wminfo.maxsecret = totalsecret;
    wminfo.maxfrags = 0;
    if ( gamemode == commercial )
	wminfo.partime = 35*cpars[gamemap-1];
    else
	wminfo.partime = gameepisode<=3 ? 35*pars[gameepisode][gamemap] : 0;
    wminfo.pnum = consoleplayer;

    for (i=0 ; i<MAXPLAYERS ; i++)
    {
	wminfo.plyr[i].in = playeringame[i];
	wminfo.plyr[i].skills = players[i].killcount;
	wminfo.plyr[i].sitems = players[i].itemcount;
	wminfo.plyr[i].ssecret = players[i].secretcount;
	wminfo.plyr[i].stime = leveltime;
	memcpy (wminfo.plyr[i].frags, players[i].frags
		, sizeof(wminfo.plyr[i].frags));
    }

    gamestate = GS_INTERMISSION;
    viewactive = false;
    automapactive = false;

    if (statcopy)
	memcpy (statcopy, &wminfo, sizeof(wminfo));

    HL_Build();
    WI_Start (&wminfo);
}


//
// G_WorldDone
//
void G_WorldDone (void)
{
    gameaction = ga_worlddone;

    if (secretexit)
	players[consoleplayer].didsecret = true;

    if ( gamemode == commercial )
    {
	switch (gamemap)
	{
	  case 15:
	  case 31:
	    if (!secretexit)
		break;
	  case 6:
	  case 11:
	  case 20:
	  case 30:
	    F_StartFinale ();
	    break;
	}
    }
}

void G_DoWorldDone (void)
{
    gamestate = GS_LEVEL;
    gamemap = wminfo.next+1;
    G_DoLoadLevel ();
    gameaction = ga_nothing;
    viewactive = true;
}



//
// G_InitFromSavegame
// Can be called by the startup code or the menu task.
//
extern boolean setsizeneeded;
void R_ExecuteSetViewSize (void);

char	savename[256];

void G_LoadGame (char* name)
{
    strcpy (savename, name);
    gameaction = ga_loadgame;
}

// Legacy saves use the same episode/map bytes for E1M1 and MAP01.
// Verify the stored geometry counts before changing any live level state.
static boolean G_SaveMapMatches(const byte *data, int length)
{
    char name[16];
    int episode=data[1],map=data[2];
    if(gamemode==commercial)snprintf(name,sizeof(name),"MAP%02d",map);
    else snprintf(name,sizeof(name),"E%dM%d",episode,map);
    int lump=W_CheckNumForName(name);
    if(!map||lump<0||lump>=numlumps-ML_SECTORS)return false;
    int sectors=W_LumpLength(lump+ML_SECTORS)/sizeof(mapsector_t);
    int lines=W_LumpLength(lump+ML_LINEDEFS)/sizeof(maplinedef_t);
    for(int i=0;i<=length-NOTICE_SAVE_BYTES-9;i++){
        if(data[i]!=0x1d||memcmp(data+i+1,"DNOTICE1",8))continue;
        int door=i+1+NOTICE_SAVE_BYTES;
        if(memcmp(data+door,"DOR\1",4))continue;
        unsigned count;
        memcpy(&count,data+door+4,4);
        if(count!=(unsigned)sectors||length-door-8<sectors)return false;
        int dig=door+8+sectors;
        if(length-dig>=8&&!memcmp(data+dig,"DIG2",4)){
            int savedLines;
            memcpy(&savedLines,data+dig+4,4);
            return savedLines==lines;
        }
        return true;
    }
    return false;
}

#define VERSIONSIZE		16


static boolean G_CompatibleSave(const byte *data,int length)
{
    char version[VERSIONSIZE];
    const int header=SAVESTRINGSIZE+VERSIONSIZE;
    snprintf(version,sizeof(version),"native %i-%zu",VERSION,sizeof(void*)*CHAR_BIT);
    return length>=header+10 && !memcmp(data+SAVESTRINGSIZE,version,strlen(version)+1)
        && G_SaveMapMatches(data+header,length-header);
}

// Reject before scheduling a load so startup can still enter the title loop.
boolean G_LoadSlot(int slot)
{
    char path[256];
    G_SlotPath(path,slot);
    FILE *f=fopen(path,"rb");
    if(!f)return false;
    long size=fseek(f,0,SEEK_END)==0?ftell(f):-1;
    rewind(f);
    byte *data=size>0&&size<=INT_MAX?malloc(size):NULL;
    boolean valid=data&&fread(data,1,size,f)==(size_t)size&&G_CompatibleSave(data,(int)size);
    fclose(f);
    free(data);
    if(!valid){
        fprintf(stderr,"Save rejected: %s does not match the loaded map or save format.\n",path);
        return false;
    }
    G_LoadGame(path);
    return true;
}

void G_DoLoadGame (void)
{
    int length,i,a,b,c;
    gameaction=ga_nothing;
    length=M_ReadFile(savename,&savebuffer);
    if(!G_CompatibleSave(savebuffer,length)){
        Z_Free(savebuffer);savebuffer=save_p=NULL;
        players[consoleplayer].message="INCOMPATIBLE SAVEGAME";
        return;
    }
    Arcade_Cancel();
    save_p=savebuffer+SAVESTRINGSIZE+VERSIONSIZE;
    gameskill = *save_p++;
    gameepisode = *save_p++;
    gamemap = *save_p++;
    for (i=0 ; i<MAXPLAYERS ; i++)
	playeringame[i] = *save_p++;

    // load a base level
    G_InitNew (gameskill, gameepisode, gamemap);

    // get the times
    a = *save_p++;
    b = *save_p++;
    c = *save_p++;
    leveltime = (a<<16) + (b<<8) + c;

    /* Retired portal saves may contain an already-consumed exit button.
       Remember the map's exit specials so those buttons can be used normally. */
    int retiredPortalBytes=(length>=2088&&!memcmp(savebuffer+length-4,"XPT1",4))?2088:0;
    int retiredPortalActive=0;
    int *exitSpecials=NULL;
    if(retiredPortalBytes)memcpy(&retiredPortalActive,savebuffer+length-retiredPortalBytes,sizeof(int));
    if(retiredPortalActive==1||retiredPortalActive==2){
        exitSpecials=calloc(numlines,sizeof(int));
        if(!exitSpecials)I_Error("Could not allocate exit compatibility data");
        for(int n=0;n<numlines;n++)if(lines[n].special==11||lines[n].special==51)exitSpecials[n]=lines[n].special;
    }
    // dearchive all the modifications
    P_UnArchivePlayers ();
    P_UnArchiveWorld ();
    P_UnArchiveThinkers ();
    P_UnArchiveSpecials ();
    HL_Reset(1);

    if (*save_p != 0x1d)
	I_Error ("Bad savegame");

    P_LoadNotices(save_p+1,length-(int)(save_p+1-savebuffer));
    if (length-(int)(save_p+1-savebuffer) >= NOTICE_SAVE_BYTES)
        P_LoadDoorDamage(save_p+1+NOTICE_SAVE_BYTES, length-(int)(save_p+1+NOTICE_SAVE_BYTES-savebuffer));
    // done
    {int offset=(int)(save_p+1-savebuffer)+NOTICE_SAVE_BYTES+8+numsectors;
     if(length>=offset)P_GlobalDigLoad(savebuffer+offset,length-offset);}
    {int arenaBytes=P_ArenaLoad(savebuffer,length-retiredPortalBytes);arenaBytes+=P_AdaptiveLoad(savebuffer,length-arenaBytes-retiredPortalBytes);int bossBytes=P_BossHealthLoad(savebuffer,length-arenaBytes-retiredPortalBytes);int packBytes=P_DeathPackLoad(savebuffer,length-arenaBytes-bossBytes-retiredPortalBytes);SV_Load(savebuffer,length-arenaBytes-bossBytes-packBytes-retiredPortalBytes);}
    if(exitSpecials){
        for(int n=0;n<numlines;n++)if(exitSpecials[n])lines[n].special=exitSpecials[n];
        free(exitSpecials);
    }
    Z_Free (savebuffer);

    if (setsizeneeded)
	R_ExecuteSetViewSize ();

    // draw the pattern into the back screen
    R_FillBackScreen ();
    RunReplay_Loaded();
}


//
// G_SaveGame
// Called by the menu task.
// Description is a 24 byte text string
//
void
G_SaveGame
( int	slot,
  char*	description )
{
    savegameslot = slot;
    strcpy (savedescription, description);
    sendsave = true;
}

int G_BuildSaveCheckpoint(const char *description,unsigned char **bytes)
{
    char name2[VERSIONSIZE];
    int i;
    size_t capacity = P_AdaptiveSave(NULL)+P_ArenaSave(NULL)+P_SaveGameBufferSize()+NOTICE_SAVE_BYTES+8+numsectors+P_GlobalDigSaveSize()+SV_SaveSize()+P_BossHealthSave(NULL)+P_DeathPackSave(NULL);
    save_p = savebuffer = calloc(1, capacity);
    if (!savebuffer) I_Error("Could not allocate savegame buffer");

    snprintf ((char*)save_p, SAVESTRINGSIZE, "%s", description);
    save_p += SAVESTRINGSIZE;
    memset (name2, 0, sizeof(name2));
    snprintf (name2, sizeof(name2), "native %i-%zu", VERSION, sizeof(void*) * CHAR_BIT);
    memcpy (save_p, name2, VERSIONSIZE);
    save_p += VERSIONSIZE;

    *save_p++ = gameskill;
    *save_p++ = gameepisode;
    *save_p++ = gamemap;
    for (i=0 ; i<MAXPLAYERS ; i++)
	*save_p++ = playeringame[i];
    *save_p++ = leveltime>>16;
    *save_p++ = leveltime>>8;
    *save_p++ = leveltime;

    P_ArchivePlayers ();
    P_ArchiveWorld ();
    P_ArchiveThinkers ();
    P_ArchiveSpecials ();

    *save_p++ = 0x1d;		// consistancy marker

    save_p += P_SaveNotices(save_p);
    save_p += P_SaveDoorDamage(save_p);
    save_p += P_GlobalDigSave(save_p);
    save_p += SV_Save(save_p);
    save_p += P_DeathPackSave(save_p);
    save_p += P_BossHealthSave(save_p);
    save_p += P_AdaptiveSave(save_p);
    save_p += P_ArenaSave(save_p);
    int length = (int)(save_p - savebuffer);
    if ((size_t)length > capacity)
	I_Error ("Savegame buffer overrun");
    byte *result=savebuffer;savebuffer=NULL;*bytes=result;return length;
}

// Menu, quicksave and -loadgame share the same slots with or without the picker.
void G_SlotPath(char *path, int slot)
{
    if (M_CheckParm("-cdrom"))
    {
        sprintf(path,"c:\\doomdata\\" SAVEGAMENAME "%d.dsg",slot);
        return;
    }
    if (M_CheckParm("-campaignsaves") || M_CheckParm("-pickgame"))
    {
        const char *campaign = gamemission == pack_tnt ? "tnt" :
            gamemission == pack_plut ? "plutonia" : gamemission == doom2 ? "doom2" : "doom";
        sprintf(path,"%s-" SAVEGAMENAME "%d.dsg",campaign,slot);
        return;
    }
    sprintf(path,SAVEGAMENAME "%d.dsg",slot);
}

void G_DoSaveGame (void)
{
    char	name[100];
    char*	description;
    int		length;

    G_SlotPath(name, savegameslot);
    description = savedescription;

    length=G_BuildSaveCheckpoint(description,&savebuffer);
    boolean written = M_WriteFile (name, savebuffer, length);
    free(savebuffer);
    savebuffer = NULL;
    gameaction = ga_nothing;
    savedescription[0] = 0;

    players[consoleplayer].message = written ? DEH_String (GGSAVED) : "COULD NOT SAVE GAME";

    // draw the pattern into the back screen
    R_FillBackScreen ();
}


//
// G_InitNew
// Can be called by the startup code or the menu task,
// consoleplayer, displayplayer, playeringame[] should be set.
//
skill_t	d_skill;
int     d_episode;
int     d_map;

void
G_DeferedInitNew
( skill_t	skill,
  int		episode,
  int		map)
{
    d_skill = skill;
    d_episode = episode;
    d_map = map;
    gameaction = ga_newgame;
}


boolean G_MapExists (int episode, int map)
{
    char	name[9];

    if (gamemode == commercial)
	sprintf (name, "MAP%02d", map);
    else
	sprintf (name, "E%dM%d", episode, map);
    return W_CheckNumForName (name) >= 0;
}

boolean G_StepMap (int step, int* episode, int* map)
{
    int		e = *episode;
    int		m = *map;
    int		tries;

    for (tries = 0; tries < 81; tries++)
    {
	m += step;
	if (gamemode == commercial)
	{
	    if (m < 1) m = 32;
	    else if (m > 32) m = 1;
	}
	else
	{
	    if (m < 1) { m = 9; e--; }
	    else if (m > 9) { m = 1; e++; }
	    if (e < 1) e = 9;
	    else if (e > 9) e = 1;
	}
	if (G_MapExists (e, m))
	{
	    *episode = e;
	    *map = m;
	    return true;
	}
    }
    return false;
}

void G_DoNewGame (void)
{
    g_localrespawn=0;
    demoplayback = false;
    netdemo = false;
    netgame = false;
    deathmatch = false;
    playeringame[1] = playeringame[2] = playeringame[3] = 0;
    respawnparm = false;
    fastparm = false;
    nomonsters = false;
    consoleplayer = 0;
    G_InitNew (d_skill, d_episode, d_map);
    if(director_record_pending){director_record_pending=0;director_demo=1;G_RecordDemo(director_take);G_BeginRecording();}
    gameaction = ga_nothing;
}

// The sky texture to be used instead of the F_SKY1 dummy.
extern  int	skytexture;


/* Keep fast-state changes idempotent across new games, level changes and
   save loads. Original skill values, including Nightmare == 4, stay intact. */
boolean G_FastMonsters(void){return fastparm||gameskill==sk_nightmare||gameskill==sk_ultraviolence2;}
static void G_ApplyFastMonsters(skill_t skill){
    static int captured,applied,normalTics[S_SARG_PAIN2-S_SARG_RUN1+1];
    static fixed_t normalShots[3];
    const int shots[3]={MT_BRUISERSHOT,MT_HEADSHOT,MT_TROOPSHOT};
    int fast=fastparm||skill==sk_nightmare||skill==sk_ultraviolence2;
    if(!captured){
        for(int i=S_SARG_RUN1;i<=S_SARG_PAIN2;++i)normalTics[i-S_SARG_RUN1]=states[i].tics;
        for(int i=0;i<3;++i)normalShots[i]=mobjinfo[shots[i]].speed;
        captured=1;
    }
    if(fast==applied)return;
    for(int i=S_SARG_RUN1;i<=S_SARG_PAIN2;++i){int t=normalTics[i-S_SARG_RUN1];states[i].tics=fast?(t>>1):t;}
    for(int i=0;i<3;++i)mobjinfo[shots[i]].speed=fast?20*FRACUNIT:normalShots[i];
    applied=fast;
}

void
G_InitNew
( skill_t	skill,
  int		episode,
  int		map )
{
    int             i;
    Arcade_NewGame();
    P_NoticeNewGame();

    if (paused)
    {
	paused = false;
	S_ResumeSound ();
    }


    if (skill > sk_ultraviolence2)
	skill = sk_ultraviolence2;


    // This was quite messy with SPECIAL and commented parts.
    // Supposedly hacks to make the latest edition work.
    // It might not work properly.
    if (episode < 1)
      episode = 1;

    if ( gamemode == retail )
    {
      if (episode > 4 && (episode>9 || !G_MapExists(episode,map)))
	episode = 4;
    }
    else if ( gamemode == shareware )
    {
      if (episode > 1)
	   episode = 1;	// only start episode 1 on shareware
    }
    else
    {
      if (episode > 3)
	episode = 3;
    }



    if (map < 1)
	map = 1;

    if ( (map > 9)
	 && ( gamemode != commercial) )
      map = 9;

    M_ClearRandom ();

    if (skill == sk_nightmare || respawnparm )
	respawnmonsters = true;
    else
	respawnmonsters = false;

    G_ApplyFastMonsters(skill);

    // force players to be initialized upon first level load
    for (i=0 ; i<MAXPLAYERS ; i++)
	players[i].playerstate = PST_REBORN;

    usergame = true;                // will be set false if a demo
    paused = false;
    demoplayback = false;
    automapactive = false;
    viewactive = true;
    gameepisode = episode;
    gamemap = map;
    gameskill = skill;

    viewactive = true;

    // set the sky map for the episode
    if ( gamemode == commercial)
    {
	skytexture = R_TextureNumForName ("SKY3");
	if (gamemap < 12)
	    skytexture = R_TextureNumForName ("SKY1");
	else
	    if (gamemap < 21)
		skytexture = R_TextureNumForName ("SKY2");
    }
    else
	switch (episode)
	{
	  case 1:
	    skytexture = R_TextureNumForName ("SKY1");
	    break;
	  case 2:
	    skytexture = R_TextureNumForName ("SKY2");
	    break;
	  case 3:
	    skytexture = R_TextureNumForName ("SKY3");
	    break;
	  case 4:	// Special Edition sky
	    skytexture = R_TextureNumForName ("SKY4");
	    break;
	}

    G_DoLoadLevel ();
}


//
// DEMO RECORDING
//
#define DEMOMARKER		0x80


void G_ReadDemoTiccmd (ticcmd_t* cmd)
{
    if(director_demo && (demo_p>=demoend || (*demo_p!=DEMOMARKER && demoend-demo_p<9))){
        memset(cmd,0,sizeof(*cmd));G_CheckDemoStatus();return;
    }
    if (*demo_p == DEMOMARKER)
    {
        if(director_demo)memset(cmd,0,sizeof(*cmd));
	// end of demo data stream
	G_CheckDemoStatus ();
	return;
    }
    if(director_demo){
        cmd->forwardmove=(signed char)*demo_p++;cmd->sidemove=(signed char)*demo_p++;
        cmd->angleturn=(short)(demo_p[0]|demo_p[1]<<8);demo_p+=2;cmd->buttons=*demo_p++;
        float look;memcpy(&look,demo_p,4);demo_p+=4;I_DirectorSetPitch(look);return;
    }
    cmd->forwardmove = ((signed char)*demo_p++);
    cmd->sidemove = ((signed char)*demo_p++);
    cmd->angleturn = ((unsigned char)*demo_p++)<<8;
    cmd->buttons = (unsigned char)*demo_p++;
}


void G_WriteDemoTiccmd (ticcmd_t* cmd)
{
    if(director_demo){
        if(demo_p>demoend-16){G_CheckDemoStatus();return;}
        *demo_p++=cmd->forwardmove;*demo_p++=cmd->sidemove;
        *demo_p++=cmd->angleturn&255;*demo_p++=(cmd->angleturn>>8)&255;*demo_p++=cmd->buttons;
        float look=I_DirectorPitch();memcpy(demo_p,&look,4);demo_p+=4;return;
    }
    if (gamekeydown['q'])           // press q to end demo recording
	G_CheckDemoStatus ();
    *demo_p++ = cmd->forwardmove;
    *demo_p++ = cmd->sidemove;
    *demo_p++ = (cmd->angleturn+128)>>8;
    *demo_p++ = cmd->buttons;
    demo_p -= 4;
    if (demo_p > demoend - 16)
    {
	// no more space
	G_CheckDemoStatus ();
	return;
    }

    G_ReadDemoTiccmd (cmd);         // make SURE it is exactly the same
}



//
// G_RecordDemo
//
void G_RecordDemo (char* name)
{
    int             i;
    int				maxsize;

    usergame = false;
    strcpy (demoname, name);
    strcat (demoname, ".lmp");
    maxsize = director_demo?16*1024*1024:0x20000;
    i = M_CheckParm ("-maxdemo");
    if (i && i<myargc-1)
	maxsize = atoi(myargv[i+1])*1024;
    demobuffer = Z_Malloc (maxsize,PU_STATIC,NULL);
    demoend = demobuffer + maxsize;

    demorecording = true;
}


void G_BeginRecording (void)
{
    int             i;

    demo_p = demobuffer;

    *demo_p++ = director_demo?223:VERSION;
    *demo_p++ = gameskill;
    *demo_p++ = gameepisode;
    *demo_p++ = gamemap;
    *demo_p++ = deathmatch;
    *demo_p++ = respawnparm;
    *demo_p++ = fastparm;
    *demo_p++ = nomonsters;
    *demo_p++ = consoleplayer;

    for (i=0 ; i<MAXPLAYERS ; i++)
	*demo_p++ = playeringame[i];
}


//
// G_PlayDemo
//

char*	defdemoname;

void G_DeferedPlayDemo (char* name)
{
    defdemoname = name;
    gameaction = ga_playdemo;
}

void G_DoPlayDemo (void)
{
    skill_t skill;
    int             i, episode, map;

    gameaction = ga_nothing;
    if(director_demo){
        int length=M_ReadFile(defdemoname,&demobuffer);demo_p=demobuffer;demoend=demobuffer+length;
        if(length<14||*demo_p!=223){Z_Free(demobuffer);director_demo=0;Director_DemoEnded(0);return;}
    }else demobuffer = demo_p = W_CacheLumpName (defdemoname, PU_STATIC);
    int demo_version = *demo_p++;
    /* DOS 1.9 and the Linux release use the same demo command format. */
    if (demo_version != 109 && demo_version != VERSION && !(director_demo && demo_version==223))
    {
      fprintf( stderr, "Demo is from a different game version!\n");
      gameaction = ga_nothing;
      if (singledemo) I_Error("Unsupported demo version: %i", demo_version);
      D_AdvanceDemo();
      return;
    }

    skill = *demo_p++;
    episode = *demo_p++;
    map = *demo_p++;
    deathmatch = *demo_p++;
    respawnparm = *demo_p++;
    fastparm = *demo_p++;
    nomonsters = *demo_p++;
    consoleplayer = *demo_p++;

    for (i=0 ; i<MAXPLAYERS ; i++)
	playeringame[i] = *demo_p++;
    if (playeringame[1])
    {
	netgame = true;
	netdemo = true;
    }

    // don't spend a lot of time in loadlevel
    precache = false;
    G_InitNew (skill, episode, map);
    precache = true;

    usergame = false;
    demoplayback = true;
}

//
// G_TimeDemo
//
void G_TimeDemo (char* name)
{
    nodrawers = M_CheckParm ("-nodraw");
    noblit = M_CheckParm ("-noblit");
    timingdemo = true;
    singletics = true;

    defdemoname = name;
    gameaction = ga_playdemo;
}


/*
===================
=
= G_CheckDemoStatus
=
= Called after a death or level completion to allow demos to be cleaned up
= Returns true if a new demo loop action will take place
===================
*/

boolean G_CheckDemoStatus (void)
{
    int             endtime;

    if(director_demo && (demorecording||demoplayback)){
        int saved=1;
        if(demorecording){*demo_p++=DEMOMARKER;saved=M_WriteFile(demoname,demobuffer,demo_p-demobuffer);}
        Z_Free(demobuffer);demobuffer=demo_p=demoend=NULL;
        demorecording=demoplayback=false;director_demo=0;usergame=true;
        memset(gamekeydown,0,sizeof(gamekeydown));Director_DemoEnded(saved);return true;
    }
    if (timingdemo)
    {
	endtime = I_GetTime ();
	I_Error ("timed %i gametics in %i realtics",gametic
		 , endtime-starttime);
    }

    if (demoplayback)
    {
	if (singledemo)
	    I_Quit ();

	Z_ChangeTag (demobuffer, PU_CACHE);
	demoplayback = false;
	netdemo = false;
	netgame = false;
	deathmatch = false;
	playeringame[1] = playeringame[2] = playeringame[3] = 0;
	respawnparm = false;
	fastparm = false;
	nomonsters = false;
	consoleplayer = 0;
	D_AdvanceDemo ();
	return true;
    }

    if (demorecording)
    {
	*demo_p++ = DEMOMARKER;
	M_WriteFile (demoname, demobuffer, demo_p - demobuffer);
	Z_Free (demobuffer);
	demorecording = false;
	I_Error ("Demo %s recorded",demoname);
    }

    return false;
}

/* Session-local rewind state; existing disk save formats stay unchanged. */
#include "p_rewind.h"
#include <limits.h>
#include "run_highlights.inc"
void G_RewindState(void) {
 REWIND_STATE(hl);
 REWIND_STATE(bodyque);REWIND_STATE(bodyqueslot);REWIND_STATE(secretexit);REWIND_STATE(g_localrespawn);
}
